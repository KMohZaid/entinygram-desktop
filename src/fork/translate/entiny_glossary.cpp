#include "entiny/translate/entiny_glossary.h"

#include "base/weak_ptr.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"
#include "lang/lang_keys.h"
#include "storage/details/storage_file_utilities.h"
#include "styles/style_layers.h"
#include "styles/style_widgets.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/labels.h"
#include "window/window_session_controller.h"

#include <QtCore/QMap>
#include <QtCore/QRegularExpression>

#include <algorithm>

namespace Entiny::Glossary {
namespace {

constexpr auto kMaxRules = 64;
constexpr auto kMaxTerm = 64;
constexpr auto kMaxBytes = 8192;
constexpr auto kMaxText = 16'384;
constexpr auto kMaxMatches = 128;
constexpr auto kMarker = 0xE000;
const auto kPersonal = u"translation_glossary_v1"_q;
const auto kPlugin = u"translation_glossary_plugin_v1"_q;

using Rules = QMap<QString, QString>;

[[nodiscard]] std::optional<Rules> Parse(const QString &text, bool canonical) {
	if (text.size() > kMaxBytes || !text.isValidUtf16()
		|| text.toUtf8().size() > kMaxBytes) {
		return std::nullopt;
	}
	auto rules = Rules();
	if (text.isEmpty()) {
		return rules;
	}
	for (const auto &line : text.split(u'\n')) {
		const auto split = line.indexOf(u'=');
		const auto term = (split < 0 ? line : line.left(split)).trimmed();
		if (!canonical && split < 0 && term.isEmpty()) {
			continue;
		}
		auto value = (split < 0 ? term : line.mid(split + 1).trimmed());
		if (!canonical && value.isEmpty()) {
			value = term;
		}
		if (rules.size() >= kMaxRules || !ValidTerm(term) || !ValidTerm(value)
			|| rules.contains(term) || (canonical && line != term + u" = "_q + value)) {
			return std::nullopt;
		}
		rules.insert(term, value);
	}
	return rules;
}

[[nodiscard]] std::optional<QString> Read(
		not_null<Main::Session*> session,
		const QString &key) {
	const auto bytes = Vault::ReadChecked(session->local(), key);
	if (!bytes || bytes->size() > kMaxBytes || !bytes->isValidUtf8()) {
		return std::nullopt;
	}
	return QString::fromUtf8(*bytes);
}

struct Store {
	explicit Store(not_null<Main::Session*> session)
	: personal(Read(session, kPersonal))
	, plugin(Read(session, kPlugin)) {
		rebuild();
		Config::TranslationGlossary.changes() | rpl::on_next([this] {
			++revision;
		}, lifetime);
	}

	void save() {
	}

	void rebuild() {
		++revision;
		ready = false;
		if (!personal || !plugin) {
			return;
		}
		const auto custom = Parse(*personal, false);
		const auto imported = Parse(*plugin, true);
		if (!custom || !imported) {
			return;
		}
		rules = *imported;
		rules.insert(*custom);
		auto terms = QStringList(rules.keys());
		std::sort(terms.begin(), terms.end(), [](const QString &a, const QString &b) {
			return a.size() > b.size();
		});
		for (auto &term : terms) {
			term = QRegularExpression::escape(term);
		}
		pattern = QRegularExpression(
			uR"((?<![\p{L}\p{M}\p{N}\p{Sk}_\x{200c}\x{200d}])(?:)"_q
			+ terms.join(u'|')
			+ uR"()(?![\p{L}\p{M}\p{N}\p{Sk}_\x{200c}\x{200d}]))"_q);
		ready = pattern.isValid();
	}

	bool set(not_null<Main::Session*> session, const QString &text, bool imported) {
		auto &stored = imported ? plugin : personal;
		if (!ready || !stored || !Parse(text, imported)) {
			return false;
		} else if (*stored == text) {
			return true;
		}
		const auto &key = imported ? kPlugin : kPersonal;
		if (text.isEmpty()) {
			Vault::Remove(session->local(), key);
		} else {
			Vault::Write(session->local(), key, text.toUtf8());
			::Storage::details::Sync();
		}
		stored = Read(session, key);
		rebuild();
		return ready && stored && *stored == text;
	}

	std::optional<QString> personal;
	std::optional<QString> plugin;
	Rules rules;
	QRegularExpression pattern;
	quint64 revision = 0;
	bool ready = false;
	rpl::lifetime lifetime;
};

[[nodiscard]] bool Plain(const QString &text) {
	static const auto unsafe = QRegularExpression(
		uR"([\p{Co}@#]|://|[\x{0}-\x{8}\x{b}\x{c}\x{e}-\x{1f}\x{7f}-\x{9f}\x{61c}\x{200e}\x{200f}\x{202a}-\x{202e}\x{2066}-\x{2069}\x{fffd}])"_q);
	return unsafe.isValid() && !unsafe.match(text).hasMatch()
		&& TextUtilities::ParseEntities(text, TextParseLinks | TextParseMentions
			| TextParseHashtags | TextParseBotCommands).entities.isEmpty();
}

} // namespace

bool ValidTerm(const QString &term) {
	static const auto forbidden = QRegularExpression(
		uR"([\p{Cc}\p{Cs}\p{Cf}\p{Co}\p{Zl}\p{Zp}=@#:/\\])"_q);
	return !term.isEmpty() && term.size() <= kMaxTerm && term.isValidUtf16()
		&& term == term.trimmed() && forbidden.isValid() && !forbidden.match(term).hasMatch();
}

bool Valid(const QString &source) {
	return Parse(source, true).has_value();
}

QString Plugin(not_null<Main::Session*> session) {
	const auto &store = Vault::ForSession<Store>(session);
	return store.ready ? *store.plugin : QString();
}

bool SetPlugin(not_null<Main::Session*> session, const QString &source) {
	return Vault::ForSession<Store>(session).set(session, source, true);
}

void Edit(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller) {
	const auto session = &controller->session();
	const auto window = base::make_weak(controller);
	box->setTitle(tr::lng_entiny_glossary_edit());
	box->setWidth(st::boxWideWidth);
	box->addRow(object_ptr<Ui::FlatLabel>(
		box, tr::lng_entiny_glossary_help(), st::boxLabel));
	const auto before = Vault::ForSession<Store>(session).personal;
	const auto input = box->addRow(object_ptr<Ui::InputField>(
		box, st::defaultInputField, Ui::InputField::Mode::MultiLine,
		tr::lng_entiny_translation_glossary(), before.value_or(QString())));
	input->setMaxLength(kMaxBytes + 1);
	input->setMaxHeight(6 * st::defaultInputField.heightMin);
	input->setMinHeight(2 * st::defaultInputField.heightMin);
	const auto error = box->addRow(object_ptr<Ui::FlatLabel>(
		box, tr::lng_entiny_glossary_invalid(), st::boxLabel));
	error->hide();
	box->addButton(tr::lng_settings_save(), [=, weak = base::make_weak(session)] {
		const auto owner = weak.get();
		if (!owner || !window.get() || &window.get()->session() != owner || !box->isBoxShown()) {
			box->closeBox();
			return;
		}
		auto &store = Vault::ForSession<Store>(owner);
		const auto text = input->getLastText();
		if (text.size() > kMaxBytes || store.personal != before
			|| !store.set(owner, text.trimmed(), false)) {
			input->showError();
			error->show();
			return;
		}
		box->closeBox();
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

std::optional<Mask> Protect(
		not_null<Main::Session*> session,
		TextWithTags &draft) {
	if (!Config::TranslationGlossary.current()) {
		return Mask();
	}
	const auto &store = Vault::ForSession<Store>(session);
	if (!store.ready) {
		return std::nullopt;
	} else if (store.rules.isEmpty()) {
		return Mask();
	}
	const auto &text = draft.text;
	if (text.size() > kMaxText || !text.isValidUtf16()) {
		return std::nullopt;
	}
	auto mask = Mask();
	auto masked = QString();
	auto offset = qsizetype();
	while (offset < text.size()) {
		const auto match = store.pattern.match(text, offset);
		if (!match.isValid()) {
			return std::nullopt;
		} else if (!match.hasMatch()) {
			break;
		}
		if (mask.replacements.isEmpty() && (!draft.tags.isEmpty() || !Plain(text))) {
			return std::nullopt;
		}
		if (mask.replacements.size() >= kMaxMatches) {
			return std::nullopt;
		}
		masked.append(QStringView(text).mid(offset, match.capturedStart() - offset));
		masked += QChar(ushort(kMarker + mask.replacements.size()));
		mask.replacements.push_back(store.rules.value(match.captured()));
		offset = match.capturedEnd();
	}
	if (!mask.replacements.isEmpty()) {
		masked.append(QStringView(text).mid(offset));
		draft.text = std::move(masked);
		mask.revision = store.revision;
	}
	return mask;
}

bool Current(not_null<Main::Session*> session, const Mask &mask) {
	return mask.replacements.isEmpty()
		|| (Config::TranslationGlossary.current()
			&& Vault::ForSession<Store>(session).revision == mask.revision);
}

bool Restore(const Mask &mask, TextWithEntities &result, int limit) {
	if (mask.replacements.isEmpty()) {
		return true;
	}
	if (!result.entities.isEmpty() || result.text.size() > kMaxText
		|| result.text.size() > limit || !result.text.isValidUtf16()) {
		return false;
	}
	auto index = qsizetype();
	auto text = QString();
	for (const auto ch : result.text) {
		if (ch.unicode() >= kMarker && ch.unicode() <= 0xF8FF) {
			if (index >= mask.replacements.size() || ch.unicode() != kMarker + index) {
				return false;
			}
			text += mask.replacements.at(index++);
		} else {
			text += ch;
		}
	}
	if (index != mask.replacements.size() || text.size() > limit || !Plain(text)) {
		return false;
	}
	result.text = std::move(text);
	return true;
}

} // namespace Entiny::Glossary

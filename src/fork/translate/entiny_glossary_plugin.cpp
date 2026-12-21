#include "entiny/translate/entiny_glossary_plugin.h"

#include "core/file_utilities.h"
#include "entiny/translate/entiny_glossary.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/labels.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QRegularExpression>

#include <optional>

namespace Entiny {
namespace {

constexpr auto kMaxPackageBytes = 16384;

struct Owner {
	base::weak_ptr<Window::SessionController> controller;
	base::weak_ptr<Main::Session> session;

	[[nodiscard]] Window::SessionController *get() const {
		const auto strong = controller.get();
		return (strong && session && &strong->session() == session.get())
			? strong
			: nullptr;
	}
};

struct Package {
	QString heading;
	QString rules;
};

bool CheckEnvelope(const QByteArray &bytes) {
	if (!bytes.isValidUtf8() || bytes.contains("\xEF\xBB\xBF")) {
		return false;
	}
	auto quoted = false;
	auto depth = 0;
	for (auto i = 0; i < bytes.size(); ++i) {
		const auto c = bytes[i];
		if (c == '"') {
			quoted = !quoted;
		} else if (quoted) {
			if (uchar(c) < 0x20) {
				return false;
			}
			// entiny: Qt also accepts non-JSON escapes.
			if (c == '\\' && (++i == bytes.size()
					|| (bytes[i] != '"' && bytes[i] != 'u'))) {
				return false;
			}
		} else if (c == '[') {
			if (++depth > 3) {
				return false;
			}
		} else if (c == ']') {
			if (--depth < 0) {
				return false;
			}
		} else if (c != ',' && c != ' ' && c != '\n' && c != '\t' && c != '\r') {
			return false;
		}
	}
	return !quoted && !depth;
}

std::optional<Package> Parse(const QByteArray &bytes) {
	if (bytes.isEmpty() || bytes.size() > kMaxPackageBytes || !CheckEnvelope(bytes)) {
		return std::nullopt;
	}
	const auto fields = QJsonDocument::fromJson(bytes).array();
	if (fields.size() != 6
		|| fields[0].toString() != u"entinygram.desktop.glossary.v1"_q
		|| fields[1].toString() != u"windows-x64"_q) {
		return std::nullopt;
	}
	static const auto idPattern = QRegularExpression(
		uR"(\A[a-z][a-z0-9]*(?:-[a-z0-9]+)*(?:\.[a-z0-9]+(?:-[a-z0-9]+)*)+\z)"_q);
	static const auto versionPattern = QRegularExpression(
		uR"(\A(?:0|[1-9][0-9]{0,5})(?:\.(?:0|[1-9][0-9]{0,5})){2}\z)"_q);
	const auto id = fields[2].toString();
	const auto version = fields[3].toString();
	const auto name = fields[4].toString();
	const auto pairs = fields[5].toArray();
	if (id.size() > 80 || !id.isValidUtf16() || !idPattern.match(id).hasMatch()
		|| version.size() > 20 || !version.isValidUtf16()
		|| !versionPattern.match(version).hasMatch()
		|| !Glossary::ValidTerm(name)
		|| pairs.isEmpty() || pairs.size() > 64) {
		return std::nullopt;
	}
	auto lines = QStringList();
	for (const auto &entry : pairs) {
		const auto pair = entry.toArray();
		if (pair.size() != 2) {
			return std::nullopt;
		}
		const auto from = pair[0].toString();
		const auto to = pair[1].toString();
		if (!Glossary::ValidTerm(from) || !Glossary::ValidTerm(to)) {
			return std::nullopt;
		}
		lines.push_back(from + u" = "_q + to);
	}
	auto rules = lines.join(u'\n');
	if (!Glossary::Valid(rules)) {
		return std::nullopt;
	}
	return Package{ name + u'\n' + id + u"  "_q + version, std::move(rules) };
}

std::optional<Package> Read(const FileDialog::OpenResult &result) {
	if (result.paths.size() != 1 || !result.remoteContent.isEmpty()) {
		return std::nullopt;
	}
	const auto path = QDir::fromNativeSeparators(result.paths.front());
	if (path.mid(1, 2) != u":/"_q || path.indexOf(u':', 2) >= 0
		|| !path.endsWith(u".json"_q, Qt::CaseInsensitive)) {
		return std::nullopt;
	}
	const auto info = QFileInfo(path);
	auto file = QFile(path);
	if (!info.isFile() || info.isSymLink() || info.size() > kMaxPackageBytes
		|| !file.open(QIODevice::ReadOnly | QIODevice::Unbuffered)
		|| file.isSequential()) {
		return std::nullopt;
	}
	const auto size = file.size();
	if (size <= 0 || size > kMaxPackageBytes) {
		return std::nullopt;
	}
	const auto bytes = file.read(kMaxPackageBytes + 1);
	if (file.error() != QFile::NoError || bytes.size() != size || !file.atEnd()) {
		return std::nullopt;
	}
	return Parse(bytes);
}

void AddText(not_null<Ui::GenericBox*> box, const QString &value) {
	const auto label = box->addRow(object_ptr<Ui::FlatLabel>(
		box, value, st::boxLabel));
	label->setBreakEverywhere(true);
}

void Review(
		not_null<Ui::GenericBox*> box,
		const Owner &owner,
		const QString &current,
		const Package &change) {
	const auto removing = change.rules.isEmpty();
	box->setTitle(tr::lng_entiny_glossary_plugin());
	box->setWidth(st::boxWideWidth);
	AddText(box, removing
		? tr::lng_entiny_glossary_plugin_remove(tr::now)
		: tr::lng_entiny_glossary_plugin_preview(tr::now));
	if (!removing) {
		AddText(box, change.heading);
	}
	AddText(box, removing ? current : change.rules);
	box->addButton(removing ? tr::lng_box_remove() : tr::lng_settings_apply(), [=] {
		const auto strong = owner.get();
		if (!strong || !box->isBoxShown()) {
			return;
		}
		const auto session = &strong->session();
		const auto applied = (Glossary::Plugin(session) == current)
			&& Glossary::SetPlugin(session, change.rules);
		const auto guard = owner;
		box->closeBox();
		if (const auto live = guard.get()) {
			if (!applied) {
				live->showToast(tr::lng_entiny_glossary_plugin_failed(tr::now));
			}
			ShowGlossaryPlugin(live);
		}
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

} // namespace

void ShowGlossaryPlugin(not_null<Window::SessionController*> controller) {
	const auto owner = Owner{ controller, &controller->session() };
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		const auto live = owner.get();
		if (!live) {
			box->closeBox();
			return;
		}
		const auto current = Glossary::Plugin(&live->session());
		box->setTitle(tr::lng_entiny_glossary_plugin());
		box->setWidth(st::boxWideWidth);
		AddText(box, tr::lng_entiny_glossary_plugin_about(tr::now));
		AddText(box, current.isEmpty()
			? tr::lng_entiny_glossary_plugin_empty(tr::now)
			: current);
		const auto review = [=](Package change) {
			if (!owner.get() || !box->isBoxShown()) {
				return;
			}
			const auto guard = owner;
			auto next = Box(Review, guard, current, std::move(change));
			box->closeBox();
			if (const auto strong = guard.get()) {
				strong->show(std::move(next));
			}
		};
		const auto open = crl::guard(box, [=](FileDialog::OpenResult &&result) {
			const auto strong = owner.get();
			if (!strong || !box->isBoxShown()) {
				return;
			}
			if (auto package = Read(result)) {
				review(std::move(*package));
			} else {
				strong->showToast(tr::lng_entiny_glossary_plugin_invalid(tr::now));
			}
		});
		box->addButton(tr::lng_entiny_glossary_plugin_choose(), [=] {
			FileDialog::GetOpenPath(
				box.get(),
				tr::lng_entiny_glossary_plugin_choose(tr::now),
				u"JSON (*.json)"_q,
				open);
		});
		if (!current.isEmpty()) {
			box->addLeftButton(tr::lng_box_remove(), [=] { review({}); });
		}
		box->addButton(tr::lng_close(), [=] { box->closeBox(); });
	}));
}

} // namespace Entiny

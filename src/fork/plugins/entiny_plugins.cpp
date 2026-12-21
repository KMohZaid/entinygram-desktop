#include "entiny/plugins/entiny_plugins.h"

#include "core/application.h"
#include "core/file_utilities.h"
#include "entiny/config/entiny_config.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "entiny/vault/entiny_vault.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "settings/settings_builder.h"
#include "storage/details/storage_file_utilities.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/widgets/checkbox.h"
#include "ui/widgets/labels.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_settings.h"
#include "styles/style_widgets.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QRegularExpression>

namespace Settings::EntinyPages {
namespace {

constexpr auto kMaxBytes = 65536;
constexpr auto kMaxPackages = 8;
const auto kRegistry = u"desktop_plugins_v1"_q;

struct Owner {
	base::weak_ptr<Window::SessionController> controller;
	base::weak_ptr<Main::Session> session;

	[[nodiscard]] Window::SessionController *get() const {
		const auto strong = controller.get();
		return (strong && session && &strong->session() == session.get()
			&& ::Entiny::Config::DesktopPlugins.current()) ? strong : nullptr;
	}
};

struct Package {
	QString id;
	QString version;
	QByteArray bytes;
	bool selected = false;
};

struct Registry {
	QByteArray original;
	QMap<QString, Package> packages;
};

bool ValidEnvelope(const QByteArray &bytes) {
	if (bytes.isEmpty() || bytes.size() > kMaxBytes
		|| !bytes.isValidUtf8() || bytes.startsWith("\xEF\xBB\xBF")) {
		return false;
	}
	auto quoted = false;
	for (auto i = 0; i < bytes.size(); ++i) {
		const auto ch = bytes[i];
		if (ch == '"') {
			quoted = !quoted;
		} else if (quoted) {
			if (uchar(ch) < 0x20 || (ch == '\\' && (++i == bytes.size()
					|| !QByteArrayLiteral("\"\\/bfnrtu").contains(bytes[i])))) {
				return false;
			}
		} else if (!QByteArrayLiteral("[], \r\n\t").contains(ch)) {
			return false;
		}
	}
	return !quoted;
}

std::optional<Package> Parse(const QByteArray &bytes, bool &python) {
	if (!ValidEnvelope(bytes)) {
		return std::nullopt;
	}
	const auto fields = QJsonDocument::fromJson(bytes).array();
	if (fields.size() != 7
		|| fields[0].toString() != u"entinygram.desktop.script.v1"_q
		|| fields[1].toString() != u"windows-x64"_q
		|| fields[5].toString() != u"text.preview"_q) {
		return std::nullopt;
	}
	static const auto idPattern = QRegularExpression(
		u"\\A[a-z][a-z0-9]*(?:[.-][a-z0-9]+)*\\z"_q);
	static const auto versionPattern = QRegularExpression(
		u"\\A(?:0|[1-9][0-9]{0,5})(?:\\.(?:0|[1-9][0-9]{0,5})){2}\\z"_q);
	const auto id = fields[3].toString();
	const auto version = fields[4].toString();
	const auto source = fields[6].toString();
	if (id.size() > 80 || !idPattern.match(id).hasMatch()
		|| version.size() > 20 || !versionPattern.match(version).hasMatch()
		|| source.isEmpty() || !source.isValidUtf16() || source.contains(u'\0')) {
		return std::nullopt;
	}
	python = (fields[2].toString() == u"exteragram-python311"_q);
	if (fields[2].toString() != u"inugram-quickjs"_q) {
		return std::nullopt;
	}
	return Package{ id, version, bytes };
}

QByteArray ReadPackage(const FileDialog::OpenResult &result) {
	if (result.paths.size() != 1 || !result.remoteContent.isEmpty()) {
		return {};
	}
	const auto path = QDir::fromNativeSeparators(result.paths.front());
	if (path.mid(1, 2) != u":/"_q || path.indexOf(u':', 2) >= 0
		|| !path.endsWith(u".json"_q, Qt::CaseInsensitive)) {
		return {};
	}
	const auto info = QFileInfo(path);
	auto file = QFile(path);
	if (!info.isFile() || info.isSymLink() || info.size() > kMaxBytes
		|| !file.open(QIODevice::ReadOnly | QIODevice::Unbuffered)
		|| file.isSequential()) {
		return {};
	}
	const auto bytes = file.read(kMaxBytes + 1);
	return (file.error() == QFile::NoError && file.atEnd()
		&& bytes.size() == file.size()) ? bytes : QByteArray();
}

std::optional<Registry> Load(not_null<Main::Session*> session) {
	const auto bytes = ::Entiny::Vault::ReadChecked(session->local(), kRegistry);
	if (!bytes) {
		return std::nullopt;
	}
	auto result = Registry{ *bytes, {} };
	if (bytes->isEmpty()) {
		return result;
	}
	const auto entries = QJsonDocument::fromJson(*bytes).array();
	if (entries.isEmpty() || entries.size() > kMaxPackages) {
		return std::nullopt;
	}
	for (const auto &entry : entries) {
		const auto row = entry.toArray();
		if (row.size() != 2 || !row[0].isBool() || !row[1].isString()) {
			return std::nullopt;
		}
		auto python = false;
		auto package = Parse(row[1].toString().toUtf8(), python);
		if (!package || result.packages.contains(package->id)) {
			return std::nullopt;
		}
		package->selected = row[0].toBool();
		result.packages.insert(package->id, *package);
	}
	return result;
}

bool Save(not_null<Main::Session*> session, const Registry &registry) {
	using namespace ::Entiny::Vault;
	const auto &local = session->local();
	if (registry.packages.size() > kMaxPackages
		|| ReadChecked(local, kRegistry) != registry.original) {
		return false;
	}
	auto rows = QJsonArray();
	for (const auto &package : registry.packages) {
		rows.append(QJsonArray{ package.selected, QString::fromUtf8(package.bytes) });
	}
	auto bytes = QByteArray();
	if (rows.isEmpty()) {
		Remove(local, kRegistry);
	} else {
		bytes = QJsonDocument(rows).toJson(QJsonDocument::Compact);
		Write(local, kRegistry, bytes);
		::Storage::details::Sync();
	}
	return ReadChecked(local, kRegistry) == bytes;
}

struct ScanResult {
	QString text;
	bool high = false;
};

ScanResult Scan(const QByteArray &bytes) {
	const auto source = QJsonDocument::fromJson(bytes).array().at(6).toString();
	auto result = ScanResult();
	const auto check = [&](const QString &pattern, const QString &label, bool high) {
		if (QRegularExpression(pattern).match(source).hasMatch()) {
			result.high |= high;
			result.text += u"\n"_q + (high
				? tr::lng_entiny_plugins_high(tr::now)
				: tr::lng_entiny_plugins_medium(tr::now)) + u" — "_q + label;
		}
	};
	check(uR"re(\b(?:eval|Function|import|require)\s*\(|\bconstructor\s*\()re"_q,
		tr::lng_entiny_plugins_code(tr::now), true);
	check(uR"re(\b(?:child_process|spawn|spawnSync|execSync|execFile|Deno\.Command|WScript\.Shell|ShellExecuteW?|CreateProcessW?)\b)re"_q,
		tr::lng_entiny_plugins_process(tr::now), true);
	check(uR"re((?i)\b(?:http|ws)://|(?:https|wss)://(?:[^\s/'"<>@]+@|discord(?:app)?\.com/api/webhooks|api\.telegram\.org/bot|webhook\.site/))re"_q,
		tr::lng_entiny_plugins_url(tr::now), true);
	check(uR"re((?:\\(?:x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4})){8,})re"_q,
		tr::lng_entiny_plugins_hidden(tr::now), true);
	check(uR"re(\b(?:fetch|XMLHttpRequest|WebSocket|sendBeacon|axios|undici)\b|['"](?:node:)?(?:https?|net|tls|dgram|dns)['"])re"_q,
		tr::lng_entiny_plugins_network(tr::now), false);
	check(uR"re(['"](?:node:)?fs(?:/promises)?['"]|\b(?:fs|Deno|Bun)\s*\.\s*(?:promises|file|write|read|open|remove|unlink|mkdir)\w*)re"_q,
		tr::lng_entiny_plugins_files(tr::now), false);
	check(uR"re([A-Za-z0-9+/_-]{4096,})re"_q,
		tr::lng_entiny_plugins_blob(tr::now), false);
	result.text = u"\n\n"_q + tr::lng_entiny_plugins_scan(tr::now) + (result.text.isEmpty()
		? u"\n"_q + tr::lng_entiny_plugins_none(tr::now)
		: result.text);
	return result;
}

void Review(
		not_null<Ui::GenericBox*> box,
		const Owner &owner,
		const Registry &registry,
		const Package &package,
		bool importing) {
	box->setTitle(tr::lng_entiny_plugins_list());
	box->setWidth(st::boxWideWidth);
	const auto scan = importing ? Scan(package.bytes) : ScanResult();
	const auto label = box->addRow(object_ptr<Ui::FlatLabel>(
		box,
		package.id + u"  "_q + package.version + u"\n\n"_q
			+ tr::lng_entiny_plugins_about(tr::now) + scan.text,
		st::boxLabel));
	label->setBreakEverywhere(true);
	const auto consent = scan.high ? box->addRow(object_ptr<Ui::Checkbox>(
		box, tr::lng_entiny_plugins_consent(tr::now), false)) : nullptr;
	const auto selected = importing ? nullptr : box->addRow(
		object_ptr<Ui::Checkbox>(box,
			tr::lng_entiny_plugins_enabled(tr::now), package.selected));
	const auto remove = importing ? nullptr : box->addRow(
		object_ptr<Ui::Checkbox>(box, tr::lng_box_remove()));
	box->addButton(tr::lng_settings_save(), [=] {
		const auto strong = owner.get();
		if (!strong || !box->isBoxShown()) {
			return;
		}
		if (consent && !consent->checked()) {
			strong->showToast(tr::lng_entiny_plugins_required(tr::now));
			return;
		}
		auto next = registry;
		if (remove && remove->checked()) {
			next.packages.remove(package.id);
		} else {
			next.packages.insert(package.id, package);
			next.packages[package.id].selected = selected && selected->checked();
		}
		if (!Save(&strong->session(), next)) {
			strong->showToast(tr::lng_entiny_plugins_error(tr::now));
			return;
		}
		box->closeBox();
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

void ShowList(not_null<Window::SessionController*> controller) {
	const auto owner = Owner{ controller, &controller->session() };
	if (!owner.get()) {
		return;
	}
	const auto registry = Load(&controller->session());
	if (!registry) {
		controller->showToast(tr::lng_entiny_plugins_error(tr::now));
		return;
	}
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		auto options = std::vector<QString>{ tr::lng_entiny_plugins_add(tr::now) };
		for (const auto &package : registry->packages) {
			options.push_back((package.selected ? u"[+] "_q : QString())
				+ package.id + u"  "_q + package.version);
		}
		SingleChoiceBox(box, {
			.title = tr::lng_entiny_plugins_list(),
			.options = options,
			.initialSelection = -1,
			.callback = [=](int index) {
				const auto strong = owner.get();
				if (!strong) {
					return;
				}
				if (index > 0) {
					const auto package = registry->packages.values().at(index - 1);
					strong->show(Box(Review, owner, *registry, package, false));
					return;
				}
				FileDialog::GetOpenPath(
					Core::App().getFileDialogParent(),
					tr::lng_entiny_plugins_add(tr::now),
					u"JSON (*.json)"_q,
					[=](FileDialog::OpenResult &&result) {
						const auto live = owner.get();
						if (!live) {
							return;
						}
						auto python = false;
						const auto package = Parse(ReadPackage(result), python);
						if (!package || (registry->packages.size() >= kMaxPackages
							&& !registry->packages.contains(package->id))) {
							live->showToast(python
								? tr::lng_entiny_plugins_python(tr::now)
								: tr::lng_entiny_plugins_error(tr::now));
							return;
						}
						live->show(Box(Review, owner, *registry, *package, true));
					});
			},
		});
	}));
}

}

void BuildPlugins(Builder::SectionBuilder &builder) {
	const auto controller = builder.controller();
	auto &toggle = ::Entiny::Config::DesktopPlugins;
	AddEntinyToggle(builder, u"entiny/plugins"_q, tr::lng_entiny_plugins(), toggle);
	builder.addButton({
		.id = u"entiny/plugins-list"_q,
		.title = tr::lng_entiny_plugins_list(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] { ShowList(controller); },
		.shown = toggle.value(),
	});
}

}

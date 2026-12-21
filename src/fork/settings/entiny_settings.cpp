#include "entiny/settings/entiny_settings.h"

#include "core/click_handler_types.h"
#include "core/version.h"
#include "entiny/settings/entiny_chats_settings.h"
#include "entiny/settings/entiny_hide_clutter.h"
#include "entiny/settings/entiny_protected_content.h"
#include "entiny/settings/entiny_row_descriptions.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "lang/lang_keys.h"
#include "lang/lang_instance.h"
#include "settings/sections/settings_main.h"
#include "settings/settings_builder.h"
#include "settings/settings_common_session.h"
#include "settings/settings_search.h"
#include "ui/basic_click_handlers.h"
#include "ui/painter.h"
#include "ui/vertical_list.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"
#include "window/main_window.h"
#include "window/window_session_controller.h"
#include "styles/style_entiny_settings.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

#include <QtCore/QDate>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QRegularExpression>
#include <QtGui/QPainterPath>
#include <QtGui/QRegion>

namespace Settings {
namespace {

using namespace Builder;

[[nodiscard]] QImage ScaledLogo(int size) {
	const auto pixels = size * style::DevicePixelRatio();
	auto result = Window::LogoNoMargin().scaled(
		pixels,
		pixels,
		Qt::IgnoreAspectRatio,
		Qt::SmoothTransformation);
	result.setDevicePixelRatio(style::DevicePixelRatio());
	return result;
}

void PaintLogo(not_null<Ui::RpWidget*> widget, int size) {
	widget->paintRequest(
	) | rpl::on_next([=, logo = ScaledLogo(size)] {
		auto p = QPainter(widget.get());
		p.drawImage((widget->width() - size) / 2, 0, logo);
	}, widget->lifetime());
}

void AddEntryLogo(not_null<Ui::RpWidget*> parent) {
	const auto size = st::entinySettingsEntryLogoSize;
	const auto logo = Ui::CreateChild<Ui::RpWidget>(parent.get());
	logo->resize(size, size);
	logo->setAttribute(Qt::WA_TransparentForMouseEvents);
	PaintLogo(logo, size);
	parent->sizeValue() | rpl::on_next([=](QSize outer) {
		logo->moveToLeft(
			st::entinySettingsEntryLogoLeft,
			(outer.height() - size) / 2,
			outer.width());
	}, logo->lifetime());
}

void BuildRootHeader(SectionBuilder &builder) {
	builder.add([](const WidgetContext &ctx) {
		auto header = object_ptr<Ui::VerticalLayout>(ctx.container);
		const auto &padding = st::entinySettingsEntry.padding;
		const auto gap = st::entinySettingsNamePadding.bottom();
		header->add(object_ptr<Ui::FlatLabel>(
			header.data(),
			AppName.utf16(),
			st::settingsCoverName),
			{ padding.left(), padding.top(), padding.right(), gap });
		header->add(object_ptr<Ui::FlatLabel>(
			header.data(),
			QString::fromLatin1(AppVersionStr),
			st::settingsCoverStatus),
			{ padding.left(), 0, padding.right(), padding.top() });
		AddEntryLogo(header.data());
		return SectionBuilder::WidgetToAdd{
			.widget = std::move(header),
			.align = style::al_justify,
		};
	});
}

void BuildHeader(SectionBuilder &builder) {
	builder.add([](const WidgetContext &ctx) {
		const auto size = st::entinySettingsLogoSize;
		auto logo = object_ptr<Ui::FixedHeightWidget>(ctx.container, size);
		PaintLogo(logo.data(), size);
		return SectionBuilder::WidgetToAdd{
			.widget = std::move(logo),
			.margin = st::entinySettingsLogoPadding,
		};
	});
	builder.add([](const WidgetContext &ctx) {
		return SectionBuilder::WidgetToAdd{
			.widget = object_ptr<Ui::FlatLabel>(
				ctx.container,
				AppName.utf16(),
				st::settingsCoverName),
			.margin = st::entinySettingsNamePadding,
			.align = style::al_top,
		};
	});
	builder.add([](const WidgetContext &ctx) {
		return SectionBuilder::WidgetToAdd{
			.widget = object_ptr<Ui::FlatLabel>(
				ctx.container,
				QString::fromLatin1(AppVersionStr),
				st::settingsCoverStatus),
			.margin = st::entinySettingsVersionPadding,
			.align = style::al_top,
		};
	});
}

Type AboutId();
Type WhatsNewId();

void AddCard(SectionBuilder &builder, Fn<void(SectionBuilder&)> fill) {
	builder.add([=](const BuildContext &context) {
		if (const auto widget = std::get_if<WidgetContext>(&context)) {
			const auto card = widget->container->add(
				object_ptr<Ui::VerticalLayout>(widget->container),
				st::entinySettingsCardMargins);
			card->sizeValue() | rpl::on_next([=](QSize size) {
				if (!size.isEmpty()) {
					auto path = QPainterPath();
					const auto radius = st::entinySettingsCardRadius;
					path.addRoundedRect(QRectF(QPointF(), QSizeF(size)), radius, radius);
					card->setMask(QRegion(path.toFillPolygon().toPolygon()));
				}
			}, card->lifetime());
			auto nested = *widget;
			nested.container = card;
			auto group = SectionBuilder(nested);
			fill(group);
		} else {
			auto group = SectionBuilder(context);
			fill(group);
		}
	});
}

void BuildSections(SectionBuilder &builder) {
	BuildRootHeader(builder);
	AddCard(builder, [](SectionBuilder &card) {
		card.add([&](const BuildContext &context) {
			if (std::holds_alternative<WidgetContext>(context)) {
				AddEntinySectionRow(card, {
					.title = tr::lng_entiny_whats_new(),
					.description = EntinyRowDescription(u"entiny/section-whats-new"_q),
					.icon = &st::entinyIconWhatsNew,
				}, WhatsNewId());
			}
		});
	});
	AddCard(builder, [](SectionBuilder &card) {
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_appearance(),
			.description = EntinyRowDescription(u"entiny/section-appearance"_q),
			.icon = &st::entinyIconAppearance,
			.keywords = { u"theme"_q, u"background"_q, u"wallpaper"_q },
		}, EntinyAppearanceId());
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_home(),
			.description = EntinyRowDescription(u"entiny/section-home"_q),
			.icon = &st::entinyIconHome,
			.keywords = { u"unread"_q, u"folders"_q, u"avatar"_q, u"online"_q, u"menu"_q },
		}, EntinyHomeId());
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_profile_accounts(),
			.description = EntinyRowDescription(u"entiny/section-profile"_q),
			.icon = &st::entinyIconProfile,
			.keywords = { u"profile"_q, u"account"_q, u"id"_q, u"wallet"_q },
		}, EntinyProfileId());
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_hide_clutter(),
			.description = EntinyRowDescription(u"entiny/section-hide-clutter"_q),
			.icon = &st::entinyIconHideClutter,
			.keywords = { u"ads"_q, u"stories"_q, u"premium"_q, u"gifts"_q, u"bot"_q, u"hashtags"_q, u"call"_q, u"animation"_q },
		}, EntinyHideClutterId());
	});
	AddCard(builder, [](SectionBuilder &card) {
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_chats(),
			.description = EntinyRowDescription(u"entiny/section-chats"_q),
			.icon = &st::entinyIconChats,
			.keywords = { u"seconds"_q, u"links"_q, u"edit"_q, u"mention"_q, u"forward"_q, u"reactions"_q, u"spoilers"_q },
		}, EntinyChatsId());
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_media_calls(),
			.description = EntinyRowDescription(u"entiny/section-media"_q),
			.icon = &st::entinyIconMedia,
			.keywords = { u"audio"_q, u"video"_q, u"download"_q, u"sticker"_q, u"zip"_q },
		}, EntinyMediaId());
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_ai_translator(),
			.description = EntinyRowDescription(u"entiny/section-ai"_q),
			.icon = &st::entinyIconAiTranslator,
			.keywords = { u"ai"_q, u"translation"_q },
		}, EntinyAiId());
	});
	AddCard(builder, [](SectionBuilder &card) {
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_privacy_freedom(),
			.description = EntinyRowDescription(u"entiny/section-privacy"_q),
			.icon = &st::entinyIconPrivacy,
			.keywords = { u"drafts"_q, u"tracking"_q, u"streamer"_q, u"archive"_q, u"deleted"_q, u"edit history"_q, u"last seen"_q },
		}, EntinyPrivacyId());
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_protected(),
			.description = EntinyRowDescription(u"entiny/section-protected"_q),
			.icon = &st::entinyIconGhost,
			.keywords = { u"copy"_q, u"save"_q, u"screenshot"_q, u"sensitive"_q, u"translation"_q },
		}, EntinyProtectedContentId());
	});
	AddCard(builder, [](SectionBuilder &card) {
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_network_notifications(),
			.description = EntinyRowDescription(u"entiny/section-network"_q),
			.icon = &st::entinyIconNetwork,
			.keywords = { u"notifications"_q, u"proxy"_q, u"connection"_q },
		}, EntinyNetworkId());
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_proxy_page(),
			.description = EntinyRowDescription(u"entiny/section-proxy"_q),
			.icon = &st::entinyIconProxy,
			.keywords = { u"proxy"_q, u"rotation"_q },
		}, EntinyProxyId());
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_plugins(),
			.description = EntinyRowDescription(u"entiny/section-plugins"_q),
			.icon = &st::entinyIconPlugins,
			.keywords = { u"plugin"_q, u"inugram"_q, u"extera"_q, u"script"_q },
		}, EntinyPluginsId());
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_app_management(),
			.description = EntinyRowDescription(u"entiny/section-system"_q),
			.icon = &st::entinyIconSystem,
			.keywords = { u"crash"_q, u"report"_q, u"restart"_q },
		}, EntinySystemId());
		AddEntinySectionRow(card, {
			.title = tr::lng_entiny_about(),
			.description = EntinyRowDescription(u"entiny/section-about"_q),
			.icon = &st::entinyIconAbout,
		}, AboutId());
	});
}

void BuildLinks(SectionBuilder &builder) {
	const auto controller = builder.controller();
	const auto open = [=](const QString &url) {
		return [=] {
			UrlClickHandler::Open(
				url,
				QVariant::fromValue(ClickHandlerContext{
					.sessionWindow = base::make_weak(controller),
				}));
		};
	};

	builder.addDivider();
	builder.addSkip();
	builder.addButton({
		.id = u"entiny/channel"_q,
		.title = tr::lng_entiny_updates_channel(),
		.icon = { &st::entinyIconChannel },
		.label = rpl::single(u"@entinyGram"_q),
		.onClick = open(u"https://t.me/entinyGram"_q),
		.keywords = { u"news"_q, u"telegram"_q },
	});
	builder.addButton({
		.id = u"entiny/github"_q,
		.title = tr::lng_entiny_github(),
		.icon = { &st::entinyIconGithub },
		.label = rpl::single(u"entinyGram/desktop"_q),
		.onClick = open(u"https://github.com/entinyGram/desktop"_q),
		.keywords = { u"source"_q, u"code"_q },
	});
	builder.addButton({
		.id = u"entiny/support"_q,
		.title = tr::lng_entiny_support(),
		.icon = { &st::entinyIconHeart },
		.onClick = open(u"https://entaytion.is-a.dev/donate"_q),
		.keywords = { u"donate"_q },
	});
	builder.addSkip();
}

QStringList ReleaseEntries(const QString &name) {
	auto file = QFile(u":/entiny/changelogs/"_q + name);
	if (!file.open(QIODevice::ReadOnly)) {
		return {};
	}
	const auto text = QString::fromUtf8(file.readAll());
	const auto lang = Lang::GetInstance().id();
	const auto wanted = (lang == u"uk"_q)
		? u"## uk"_q
		: (lang == u"ru"_q)
		? u"## ru"_q
		: u"## en"_q;
	const auto links = QRegularExpression(uR"(\[([^\]]+)\]\([^)]*\))"_q);
	auto entries = QStringList();
	auto english = QStringList();
	auto section = QString();
	for (auto line : text.split(u'\n')) {
		line = line.trimmed();
		if (line.startsWith(u"## "_q)) {
			section = line;
		} else if (line.startsWith(u"- "_q)) {
			auto value = line.mid(2).replace(links, u"\\1"_q);
			if (section == wanted) {
				entries.push_back(std::move(value));
			} else if (section == u"## en"_q) {
				english.push_back(std::move(value));
			}
		}
	}
	return entries.isEmpty() ? english : entries;
}

class WhatsNew final : public Section<WhatsNew> {
public:
	WhatsNew(QWidget *parent, not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override {
		return tr::lng_entiny_whats_new();
	}
};

const auto kWhatsNewMeta = BuildHelper({
	.id = WhatsNew::Id(),
	.parentId = EntinyId(),
	.title = &tr::lng_entiny_whats_new,
	.icon = &st::entinyIconWhatsNew,
}, [](SectionBuilder &builder) {
	builder.addSkip();
	const auto addNotes = [&](rpl::producer<QString> title, const QString &file) {
		builder.addSubsectionTitle(std::move(title));
		builder.add([entries = ReleaseEntries(file)](const WidgetContext &ctx) {
			const auto content = ctx.container;
			const auto text = entries.isEmpty()
				? tr::lng_entiny_release_notes_empty(tr::now)
				: (QString(QChar(0x2022)) + u" "_q
					+ entries.join(u"\n\u2022 "_q));
			const auto label = content->add(object_ptr<Ui::FlatLabel>(
				content,
				text,
				st::boxLabel),
				st::entinySettingsNotesMargins);
			label->setSelectable(true);
			return SectionBuilder::WidgetToAdd{};
		});
	};
	addNotes(tr::lng_entiny_unreleased(), u"unreleased.md"_q);
	const auto released = QDir(u":/entiny/changelogs"_q).entryList(
		{ u"????????.md"_q }, QDir::Files, QDir::Name | QDir::Reversed);
	for (const auto &file : released) {
		const auto date = QDate::fromString(file.left(8), u"yyyyMMdd"_q);
		if (date.isValid()) {
			builder.addSkip();
			addNotes(rpl::single(date.toString(Qt::ISODate)), file);
		}
	}
});

WhatsNew::WhatsNew(
		QWidget *parent,
		not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kWhatsNewMeta.build);
	Ui::ResizeFitChild(this, content);
}

Type WhatsNewId() {
	return WhatsNew::Id();
}

class About final : public Section<About> {
public:
	About(QWidget *parent, not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override {
		return tr::lng_entiny_about();
	}
};

const auto kAboutMeta = BuildHelper({
	.id = About::Id(),
	.parentId = EntinyId(),
	.title = &tr::lng_entiny_about,
	.icon = &st::entinyIconAbout,
}, [](SectionBuilder &builder) {
	BuildHeader(builder);
	BuildLinks(builder);
});

About::About(QWidget *parent, not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kAboutMeta.build);
	Ui::ResizeFitChild(this, content);
}

Type AboutId() {
	return About::Id();
}

class EntinyMain final : public Section<EntinyMain> {
public:
	EntinyMain(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();

};

const auto kMeta = BuildHelper({
	.id = EntinyMain::Id(),
	.parentId = MainId(),
	.title = &tr::lng_entiny_settings,
	.icon = &st::menuIconEntiny,
}, [](SectionBuilder &builder) {
	BuildSections(builder);
});

EntinyMain::EntinyMain(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

rpl::producer<QString> EntinyMain::title() {
	return tr::lng_entiny_settings();
}

void EntinyMain::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	content->paintRequest() | rpl::on_next([=] {
		auto painter = QPainter(content);
		painter.fillRect(content->rect(), st::windowBgOver);
	}, content->lifetime());
	build(content, kMeta.build);
	Ui::ResizeFitChild(this, content);
}

} // namespace

Type EntinyWhatsNewId() {
	return WhatsNewId();
}

Type EntinyAboutId() {
	return AboutId();
}

Type EntinyId() {
	return EntinyMain::Id();
}

Type EntinySearchId() {
	class EntinySearch final : public Search {
	public:
		EntinySearch(
			QWidget *parent,
			not_null<Window::SessionController*> controller)
		: Search(parent, controller, EntinySearchId(), EntinyId()) {
		}
	};
	return SectionFactory<EntinySearch>::Instance();
}

void BuildEntinyEntry(SectionBuilder &builder) {
	const auto showOther = builder.showOther();
	builder.add([=](const WidgetContext &ctx) {
		auto button = object_ptr<Ui::SettingsButton>(
			ctx.container,
			tr::lng_entiny_settings(),
			st::entinySettingsEntry);
		const auto raw = button.data();
		const auto about = Ui::CreateChild<Ui::FlatLabel>(
			raw,
			tr::lng_entiny_settings_about(),
			st::entinySettingsEntryAbout);
		about->setAttribute(Qt::WA_TransparentForMouseEvents);
		AddEntryLogo(raw);
		raw->sizeValue(
		) | rpl::on_next([=](QSize outer) {
			const auto &padding = st::entinySettingsEntry.padding;
			about->resizeToWidth(
				outer.width() - padding.left() - padding.right());
			about->moveToLeft(
				padding.left(),
				st::entinySettingsEntryAboutTop,
				outer.width());
		}, raw->lifetime());
		raw->setClickedCallback([=] {
			showOther(EntinyId());
		});
		return SectionBuilder::WidgetToAdd{ .widget = std::move(button) };
	});
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
}

} // namespace Settings

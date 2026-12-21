#include "entiny/settings/entiny_ghost_mode.h"

#include "entiny/config/entiny_config.h"
#include "entiny/settings/entiny_protected_content.h"
#include "entiny/settings/entiny_row_descriptions.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "lang/lang_keys.h"
#include "settings/settings_builder.h"
#include "settings/settings_common_session.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_entiny_settings.h"
#include "styles/style_settings.h"

namespace Settings {
namespace {

using namespace Builder;

void BuildGhost(SectionBuilder &builder) {
	namespace Config = ::Entiny::Config;

	builder.addSkip();
	AddEntinyExpandable(builder, {
		.id = u"entiny/ghost-mode"_q,
		.title = tr::lng_entiny_ghost(),
		.description = EntinyRowDescription(u"entiny/ghost-mode"_q),
		.keywords = { u"read"_q, u"typing"_q, u"online"_q, u"stories"_q },
	}, Config::GhostMode, {
		{ u"entiny/ghost-reads"_q, tr::lng_entiny_ghost_reads(), &Config::GhostHideReads },
		{ u"entiny/ghost-played"_q, tr::lng_entiny_ghost_played(), &Config::GhostHidePlayed },
		{ u"entiny/ghost-story-views"_q, tr::lng_entiny_ghost_story_views(), &Config::GhostHideStoryViews },
		{ u"entiny/ghost-post-views"_q, tr::lng_entiny_ghost_post_views(), &Config::GhostHidePostViews },
		{ u"entiny/ghost-typing"_q, tr::lng_entiny_ghost_typing(), &Config::GhostHideTyping },
		{ u"entiny/ghost-online"_q, tr::lng_entiny_ghost_online(), &Config::GhostHideOnline },
	});
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/ghost-silent"_q,
		tr::lng_entiny_ghost_silent(),
		::Entiny::Config::GhostSilentSend,
		::Entiny::Config::GhostMode.value());
	AddEntinyToggle(
		builder,
		u"entiny/ghost-story-alert"_q,
		tr::lng_entiny_story_alert(),
		::Entiny::Config::GhostStoryAlert);
	AddEntinyToggle(
		builder,
		u"entiny/ghost-read-on-send"_q,
		tr::lng_entiny_ghost_read_on_send(),
		::Entiny::Config::GhostReadOnSend,
		::Entiny::Config::GhostMode.value());
	AddEntinyToggle(
		builder,
		u"entiny/ghost-chat-overrides"_q,
		tr::lng_entiny_ghost_chat_overrides(),
		Config::GhostChatOverrides);
	AddEntinyToggle(
		builder,
		u"entiny/ghost-menu"_q,
		tr::lng_entiny_ghost_menu(),
		::Entiny::Config::GhostMenuSwitch);
	builder.addSkip();
	builder.addDividerText(tr::lng_entiny_ghost_limits());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_ghost_scope());
	AddEntinyToggle(
		builder,
		u"entiny/ghost-scope-users"_q,
		tr::lng_entiny_ghost_scope_users(),
		Config::GhostExcludeUsers,
		Config::GhostMode.value(),
		true);
	AddEntinyToggle(
		builder,
		u"entiny/ghost-scope-groups"_q,
		tr::lng_entiny_ghost_scope_groups(),
		Config::GhostExcludeGroups,
		Config::GhostMode.value(),
		true);
	AddEntinyToggle(
		builder,
		u"entiny/ghost-scope-channels"_q,
		tr::lng_entiny_ghost_scope_channels(),
		Config::GhostExcludeChannels,
		Config::GhostMode.value(),
		true);
	builder.addSkip();
}

class GhostMode final : public Section<GhostMode> {
public:
	GhostMode(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();

};

const auto kMeta = BuildHelper({
	.id = GhostMode::Id(),
	.parentId = EntinyProtectedContentId(),
	.title = &tr::lng_entiny_ghost,
	.icon = &st::entinyIconGhost,
}, [](SectionBuilder &builder) {
	BuildGhost(builder);
});

GhostMode::GhostMode(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

rpl::producer<QString> GhostMode::title() {
	return tr::lng_entiny_ghost();
}

void GhostMode::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kMeta.build);
	Ui::ResizeFitChild(this, content);
}

} // namespace

Type EntinyGhostModeId() {
	return GhostMode::Id();
}

} // namespace Settings

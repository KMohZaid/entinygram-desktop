#include "entiny/settings/entiny_page_builders.h"

#include "entiny/config/entiny_config.h"
#include "entiny/privacy/entiny_shadow_ban_settings.h"
#include "entiny/deleted/entiny_archive.h"
#include "entiny/deleted/entiny_archive_media.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "lang/lang_keys.h"
#include "settings/settings_builder.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/layers/generic_box.h"
#include "window/window_session_controller.h"
#include "styles/style_settings.h"

#include <algorithm>
#include <array>

namespace Settings::EntinyPages {

using Builder::SectionBuilder;

namespace Config = ::Entiny::Config;

void BuildPrivacy(SectionBuilder &builder) {
	AddEntinyToggle(
		builder,
		u"entiny/contact-presence-enabled"_q,
		tr::lng_entiny_contact_presence_enabled(),
		Config::ContactPresenceLog);
	AddEntinyToggle(
		builder,
		u"entiny/hide-ghost-header-indicator"_q,
		tr::lng_entiny_hide_ghost_header_indicator(),
		Config::HideGhostHeaderIndicator);
	AddEntinyToggle(
		builder,
		u"entiny/ghost-chat-indicators"_q,
		tr::lng_entiny_ghost_chat_indicators(),
		Config::GhostChatIndicators);
	AddEntinyToggle(
		builder,
		u"entiny/observe-read-times"_q,
		tr::lng_entiny_observe_read_times(),
		Config::ObserveReadTimes);
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_privacy_section());
	AddEntinyToggle(
		builder,
		u"entiny/no-cloud-drafts"_q,
		tr::lng_entiny_no_cloud_drafts(),
		Config::NoCloudDrafts);
	AddEntinyToggle(
		builder,
		u"entiny/shadow-ban"_q,
		tr::lng_entiny_shadow_ban(),
		Config::ShadowBan);
	::Entiny::ShadowBan::AddListButton(builder);
	AddEntinyToggle(
		builder,
		u"entiny/streamer-mode"_q,
		tr::lng_entiny_streamer_mode(),
		Config::StreamerMode);
	builder.addDividerText(tr::lng_entiny_streamer_about());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_tracking_section());
	AddEntinyToggle(
		builder,
		u"entiny/strip-tracking"_q,
		tr::lng_entiny_strip_tracking(),
		Config::StripTracking);
	builder.addSkip();
}

void BuildAntiDeletion(SectionBuilder &builder) {
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/save-view-once"_q,
		tr::lng_entiny_save_view_once(),
		::Entiny::Config::SaveViewOnce);
	AddEntinyToggle(
		builder,
		u"entiny/peek-view-once"_q,
		tr::lng_entiny_peek_view_once(),
		::Entiny::Config::PeekViewOnce,
		::Entiny::Config::SaveViewOnce.value());
	AddEntinyToggle(
		builder,
		u"entiny/auto-save-one-time"_q,
		tr::lng_entiny_auto_save_one_time(),
		Config::AutoSaveOneTime,
		Config::SaveViewOnce.value());
	AddEntinyToggle(
		builder,
		u"entiny/resend-view-once"_q,
		tr::lng_entiny_resend_view_once_enabled(),
		Config::ResendViewOnce,
		Config::SaveViewOnce.value());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/keep-deleted"_q,
		tr::lng_entiny_keep_deleted(),
		Config::KeepDeletedMessages);
	AddEntinyToggle(
		builder,
		u"entiny/keep-archived-media"_q,
		tr::lng_entiny_keep_archived_media(),
		Config::KeepArchivedMedia,
		Config::KeepDeletedMessages.value());
	AddEntinyToggle(
		builder,
		u"entiny/keep-removed-chats"_q,
		tr::lng_entiny_keep_removed_chats(),
		Config::KeepRemovedChats);
	AddEntinyToggle(
		builder,
		u"entiny/keep-removed-chat-media"_q,
		tr::lng_entiny_keep_removed_chat_media(),
		Config::KeepRemovedChatMedia,
		Config::KeepRemovedChats.value());
	const auto controller = builder.controller();
	builder.addButton({
		.id = u"entiny/archive-media-limit"_q,
		.title = tr::lng_entiny_archive_media_limit(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([](not_null<Ui::GenericBox*> box) {
				static constexpr auto sizes = std::array{ 0, 1, 2, 5 };
				const auto chosen = std::ranges::find(sizes, ::Entiny::ArchiveMedia::LimitGiB());
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_archive_media_limit(),
					.options = {
						tr::lng_entiny_archive_no_limit(tr::now),
						u"1"_q, u"2"_q, u"5"_q,
					},
					.initialSelection = int(chosen - sizes.begin()),
					.callback = [](int index) { ::Entiny::ArchiveMedia::SetLimitGiB(sizes[index]); },
				});
			}));
		},
	});
	builder.addButton({
		.id = u"entiny/archive-retention-days"_q,
		.title = tr::lng_entiny_archive_retention(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([](not_null<Ui::GenericBox*> box) {
				static constexpr auto days = std::array{ 0, 7, 30, 90 };
				const auto chosen = std::ranges::find(days, ::Entiny::Archive::RetentionDays());
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_archive_retention(),
					.options = {
						tr::lng_entiny_archive_no_limit(tr::now),
						u"7"_q, u"30"_q, u"90"_q,
					},
					.initialSelection = int(chosen - days.begin()),
					.callback = [](int index) { ::Entiny::Archive::SetRetentionDays(days[index]); },
				});
			}));
		},
	});
	builder.addButton({
		.id = u"entiny/archive-export-json"_q,
		.title = tr::lng_entiny_archive_export_json(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] { ::Entiny::Archive::ExportJson(controller); },
	});
	builder.addButton({
		.id = u"entiny/archive-global-search"_q,
		.title = tr::lng_entiny_archive_global_search(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(::Entiny::Archive::GlobalSearchBox, controller));
		},
	});
	builder.addButton({
		.id = u"entiny/open-removed-chats"_q,
		.title = tr::lng_entiny_keep_removed_chats(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(::Entiny::Archive::RemovedChatsBox, controller));
		},
		.shown = Config::KeepRemovedChats.value(),
	});
	AddEntinyToggle(
		builder,
		u"entiny/keep-edit-history"_q,
		tr::lng_entiny_keep_edit_history(),
		Config::KeepEditHistory);
	AddEntinyToggle(
		builder,
		u"entiny/show-edit-history-diff"_q,
		tr::lng_entiny_show_edit_history_diff(),
		Config::ShowEditHistoryDiff,
		Config::KeepEditHistory.value());
	AddEntinyToggle(
		builder,
		u"entiny/local-message-edit"_q,
		tr::lng_entiny_local_edit_toggle(),
		Config::LocalMessageEdit);
	builder.addSkip();
}

} // namespace Settings::EntinyPages

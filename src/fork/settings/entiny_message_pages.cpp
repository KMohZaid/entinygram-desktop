#include "entiny/settings/entiny_page_builders.h"

#include "entiny/chats/entiny_bookmarks.h"
#include "entiny/chats/entiny_chats.h"
#include "entiny/chats/entiny_mention_separator.h"
#include "entiny/chats/entiny_side_button.h"
#include "entiny/chats/entiny_text_cleaner.h"
#include "entiny/config/entiny_config.h"
#include "entiny/menu/entiny_menu_order.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "history/view/history_view_message.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "settings/settings_builder.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/layers/generic_box.h"
#include "window/window_session_controller.h"
#include "styles/style_settings.h"

namespace Settings::EntinyPages {

using Builder::SectionBuilder;

namespace Config = ::Entiny::Config;

namespace {

void BuildChatCalendar(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addButton({
		.id = u"entiny/chat-calendar"_q,
		.title = tr::lng_entiny_chat_calendar(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([](not_null<Ui::GenericBox*> box) {
				using Mode = Config::ChatCalendar;
				const auto today = QDate::currentDate();
				const auto selected = Config::SelectedChatCalendar();
				auto modes = std::vector<Mode>();
				auto labels = std::vector<QString>();
				auto initial = 0;
				const auto add = [&](Mode mode, const QString &name) {
					const auto sample = ::Entiny::Chats::CalendarDate(today, mode);
					if (sample.isEmpty()) {
						return;
					}
					if (selected == mode) {
						initial = int(modes.size());
					}
					modes.push_back(mode);
					labels.push_back(name + u" · "_q + sample);
				};
				add(Mode::Telegram, tr::lng_entiny_calendar_default(tr::now));
				add(Mode::Persian, tr::lng_entiny_calendar_persian(tr::now));
				add(Mode::IslamicCivil, tr::lng_entiny_calendar_islamic_civil(tr::now));
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_chat_calendar(),
					.options = labels,
					.initialSelection = initial,
					.callback = [modes](int index) {
						Config::SetChatCalendar(modes[index]);
					},
				});
			}));
		},
	});
}

void BuildMessageTimeSize(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addButton({
		.id = u"entiny/message-time-size"_q,
		.title = tr::lng_entiny_message_time_size(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([](not_null<Ui::GenericBox*> box) {
				constexpr auto first = Config::kMinMessageTimeSize;
				auto labels = std::vector<QString>();
				for (auto i = first; i <= Config::kMaxMessageTimeSize; ++i) {
					auto label = QString::number(i);
					if (i == Config::kDefaultMessageTimeSize) {
						label += u" · "_q + tr::lng_entiny_message_text_default(tr::now);
					}
					labels.push_back(std::move(label));
				}
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_message_time_size(),
					.options = labels,
					.initialSelection = Config::MessageTimeSize() - first,
					.callback = [](int index) {
						Config::SetMessageTimeSize(Config::kMinMessageTimeSize + index);
					},
				});
			}));
		},
	});
}

void BuildMessageTextSize(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addButton({
		.id = u"entiny/message-text-size"_q,
		.title = tr::lng_entiny_message_text_size(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([](not_null<Ui::GenericBox*> box) {
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_message_text_size(),
					.options = {
						u"−4"_q,
						u"−2"_q,
						tr::lng_entiny_message_text_default(tr::now),
						u"+2"_q,
						u"+4"_q,
					},
					.initialSelection = (Config::MessageTextSizeOffset() + 4) / 2,
					.callback = [](int index) {
						Config::SetMessageTextSizeOffset(2 * index - 4);
					},
				});
			}));
		},
	});
}

} // namespace

void BuildChats(SectionBuilder &builder) {
	AddEntinyToggle(builder, u"entiny/merge-messages"_q, tr::lng_entiny_merge_messages(), ::Entiny::Config::MergeMessages);
	AddEntinyToggle(
		builder,
		u"entiny/hide-blocked-messages"_q,
		tr::lng_entiny_hide_blocked_messages(),
		Config::HideBlockedMessages);
	AddEntinyToggle(
		builder,
		u"entiny/hidden-forum-topics"_q,
		tr::lng_entiny_hidden_forum_topics(),
		Config::HiddenForumTopics);
	AddEntinyToggle(
		builder,
		u"entiny/hide-reply-background"_q,
		tr::lng_entiny_hide_reply_background(),
		Config::HideReplyBackground);
	const auto controller = builder.controller();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_formatting());
	BuildMessageTextSize(builder);
	BuildMessageTimeSize(builder);
	BuildChatCalendar(builder);
	AddEntinyToggle(
		builder,
		u"entiny/chats-seconds"_q,
		tr::lng_entiny_chats_seconds(),
		Config::ShowSeconds);
	AddEntinyToggle(
		builder,
		u"entiny/chats-exact-counts"_q,
		tr::lng_entiny_chats_exact_counts(),
		Config::ExactCounts);
	AddEntinyToggle(
		builder,
		u"entiny/compact-edited"_q,
		tr::lng_entiny_compact_edited(),
		Config::CompactEdited);
	AddEntinyOption(
		builder,
		u"entiny/unlimited-message-width"_q,
		tr::lng_entiny_unlimited_message_width(),
		HistoryView::kOptionUnlimitedMessageWidth);
	AddEntinyToggle(
		builder,
		u"entiny/show-edit-time"_q,
		tr::lng_entiny_show_edit_time(),
		Config::ShowEditTime);
	AddEntinyToggle(
		builder,
		u"entiny/show-media-size"_q,
		tr::lng_entiny_show_media_size(),
		Config::ShowMediaSize);
	AddEntinyToggle(
		builder,
		u"entiny/message-details"_q,
		tr::lng_entiny_message_details_toggle(),
		Config::MessageDetails);
	AddEntinyToggle(
		builder,
		u"entiny/message-insights"_q,
		tr::lng_entiny_message_insights(),
		Config::MessageInsights);
	AddEntinyToggle(
		builder,
		u"entiny/chats-show-spoilers"_q,
		tr::lng_entiny_chats_show_spoilers(),
		Config::ShowSpoilers);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_confirmations());
	AddEntinyToggle(
		builder,
		u"entiny/confirm-stickers"_q,
		tr::lng_entiny_confirm_stickers(),
		Config::ConfirmSendStickers);
	AddEntinyToggle(
		builder,
		u"entiny/confirm-gifs"_q,
		tr::lng_entiny_confirm_gifs(),
		Config::ConfirmSendGifs);
	AddEntinyToggle(
		builder,
		u"entiny/confirm-voice"_q,
		tr::lng_entiny_confirm_voice(),
		Config::ConfirmSendVoice);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_message_input());
	AddEntinyToggle(
		builder,
		u"entiny/typing-status-spoof"_q,
		tr::lng_entiny_typing_status_spoof(),
		Config::TypingStatusSpoof);
	AddEntinyToggle(
		builder,
		u"entiny/input-actions"_q,
		tr::lng_entiny_input_actions(),
		Config::InputActions);
	AddEntinyToggle(
		builder,
		u"entiny/message-calculator"_q,
		tr::lng_entiny_message_calculator(),
		Config::MessageCalculator);
	AddEntinyToggle(
		builder,
		u"entiny/chats-no-previews"_q,
		tr::lng_entiny_chats_no_previews(),
		Config::NoLinkPreviews);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_forwarding());
	AddEntinyToggle(
		builder,
		u"entiny/send-link-preview-media"_q,
		tr::lng_entiny_send_link_preview_media(),
		Config::SendLinkPreviewMedia);
	AddEntinyToggle(
		builder,
		u"entiny/selection-no-quote-button"_q,
		tr::lng_entiny_selection_no_quote_button(),
		Config::SelectionNoQuoteButton);
	AddEntinyToggle(
		builder,
		u"entiny/show-forward-time"_q,
		tr::lng_entiny_show_forward_time(),
		Config::ShowForwardTime);
	AddEntinyToggle(
		builder,
		u"entiny/no-forward-limit"_q,
		tr::lng_entiny_no_forward_limit(),
		Config::NoForwardLimit);
	AddEntinyToggle(
		builder,
		u"entiny/no-forward-selection-cap"_q,
		tr::lng_entiny_no_forward_selection_cap(),
		Config::NoForwardSelectionCap);
	builder.addButton({
		.id = u"entiny/side-button-action"_q,
		.title = tr::lng_entiny_side_button_action(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(
				::Entiny::Chats::ChooseSideButtonAction,
				&controller->session()));
		},
	});
	builder.addDividerText(tr::lng_entiny_side_button_action_info());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_navigation());
	AddEntinyToggle(
		builder,
		u"entiny/bookmarks-enabled"_q,
		tr::lng_entiny_bookmarks_enabled(),
		Config::BookmarksEnabled);
	builder.addButton({
		.id = u"entiny/open-bookmarks"_q,
		.title = tr::lng_entiny_bookmarks(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] { controller->show(Box(::Entiny::Bookmarks::ShowBox, controller)); },
		.shown = Config::BookmarksEnabled.value(),
	});
	AddEntinyToggle(
		builder,
		u"entiny/jump-to-beginning"_q,
		tr::lng_entiny_jump_to_beginning(),
		Config::JumpToBeginning);
	AddEntinyToggle(
		builder,
		u"entiny/hide-pinned-forever"_q,
		tr::lng_entiny_hide_pinned_forever(),
		Config::HidePinnedForever);
	AddEntinyToggle(
		builder,
		u"entiny/pinned-return"_q,
		tr::lng_entiny_pinned_return(),
		Config::PinnedJumpReturn);
	AddEntinyToggle(
		builder,
		u"entiny/create-supergroup"_q,
		tr::lng_entiny_create_supergroup(),
		Config::CreateAsSupergroup);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_mentions_search());
	AddEntinyToggle(
		builder,
		u"entiny/mention-separator"_q,
		tr::lng_entiny_mention_separator(),
		Config::MentionSeparator);
	builder.addButton({
		.id = u"entiny/mention-separator-picker"_q,
		.title = tr::lng_entiny_mention_separator_picker(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(
				::Entiny::Chats::ChooseMentionSeparator,
				&controller->session()));
		},
		.shown = Config::MentionSeparator.value(),
	});
	AddEntinyToggle(
		builder,
		u"entiny/mention-separator-bots"_q,
		tr::lng_entiny_mention_separator_bots(),
		Config::MentionSeparatorBots,
		Config::MentionSeparator.value());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_reactions());
	AddEntinyToggle(
		builder,
		u"entiny/disable-set-reactions"_q,
		tr::lng_entiny_disable_set_reactions(),
		Config::DisableSetReactions);
	AddEntinyToggle(
		builder,
		u"entiny/instant-read-reactions"_q,
		tr::lng_entiny_instant_read_reactions(),
		Config::InstantReadReactions);
	AddEntinyToggle(
		builder,
		u"entiny/confirm-reaction"_q,
		tr::lng_entiny_confirm_reaction(),
		Config::ConfirmNonMemberReaction);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_links_browser());
	AddEntinyToggle(
		builder,
		u"entiny/chats-skip-confirm"_q,
		tr::lng_entiny_chats_skip_confirm(),
		Config::SkipLinkConfirm);
	builder.addDividerText(tr::lng_entiny_chats_about());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/zalgo-filter"_q,
		tr::lng_entiny_zalgo_filter(),
		Config::ZalgoFilter);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_chat_actions());
	AddEntinyToggle(
		builder,
		u"entiny/bell-in-chat-menu"_q,
		tr::lng_entiny_bell_in_chat_menu(),
		Config::BellInChatMenu);
	AddEntinyToggle(
		builder,
		u"entiny/add-to-folder-in-chat"_q,
		tr::lng_entiny_add_to_folder_in_chat(),
		Config::AddToFolderInChat);
	AddEntinyToggle(
		builder,
		u"entiny/group-chat-actions"_q,
		tr::lng_entiny_group_chat_actions(),
		Config::GroupEntinyChatActions);
	AddEntinyToggle(
		builder,
		u"entiny/custom-chat-menu-order"_q,
		tr::lng_entiny_custom_chat_menu_order(),
		Config::ChatMenuOrder,
		Config::GroupEntinyChatActions.value());
	builder.addButton({
		.id = u"entiny/chat-menu-order"_q,
		.title = tr::lng_entiny_chat_menu_order(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(
				::Entiny::MenuOrder::OrderBox,
				::Entiny::MenuOrder::Menu::ChatActions));
		},
		.shown = rpl::combine(
			Config::GroupEntinyChatActions.value(),
			Config::ChatMenuOrder.value(),
			[](bool group, bool order) { return group && order; }),
	});
	AddEntinyToggle(
		builder,
		u"entiny/jump-to-discussion"_q,
		tr::lng_entiny_jump_to_discussion_setting(),
		Config::JumpToDiscussion);
	builder.addSkip();
}

void BuildRegex(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_regex_clean());
	AddEntinyToggle(
		builder,
		u"entiny/regex-clean"_q,
		tr::lng_entiny_regex_clean(),
		Config::RegexClean);
	builder.addButton({
		.id = u"entiny/regex-clean-patterns"_q,
		.title = tr::lng_entiny_regex_pattern(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(
				::Entiny::TextCleaner::PatternsBox,
				&controller->session()));
		},
		.shown = Config::RegexClean.value(),
	});
	builder.addSkip();
}

} // namespace Settings::EntinyPages

#include "entiny/settings/entiny_page_builders.h"

#include "dialogs/dialogs_entry.h"
#include "entiny/config/entiny_config.h"
#include "entiny/menu/entiny_menu_order.h"
#include "entiny/settings/entiny_chats_settings.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "info/profile/info_profile_actions.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "settings/settings_builder.h"
#include "ui/layers/generic_box.h"
#include "window/window_session_controller.h"
#include "styles/style_entiny_settings.h"
#include "styles/style_settings.h"

namespace Settings::EntinyPages {

using Builder::SectionBuilder;

namespace Config = ::Entiny::Config;

void BuildDialogs(SectionBuilder &builder) {
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_folders());
	AddEntinyToggle(
		builder,
		u"entiny/hide-folder-counters"_q,
		tr::lng_entiny_hide_folder_counters(),
		Config::HideFolderCounters);
	AddEntinyToggle(
		builder,
		u"entiny/unread-chats-first"_q,
		tr::lng_entiny_unread_chats_first(),
		Config::UnreadChatsFirst);
	AddEntinyToggle(
		builder,
		u"entiny/unread-chats-alphabetical"_q,
		tr::lng_entiny_unread_chats_alphabetical(),
		Config::UnreadChatsAlphabetical);
	builder.addDividerText(tr::lng_entiny_unread_chats_alphabetical_info());
	AddEntinyOption(
		builder,
		u"entiny/chats-unread-top"_q,
		tr::lng_entiny_chats_unread_top(),
		::Dialogs::kOptionDialogsUnreadOnTop);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_chats_list());
	AddEntinyToggle(
		builder,
		u"entiny/ios-chat-list"_q,
		tr::lng_entiny_ios_chat_list(),
		Config::IosChatList);
	AddEntinyToggle(
		builder,
		u"entiny/chats-hide-preview"_q,
		tr::lng_entiny_chats_hide_preview(),
		Config::HideChatPreview);
	AddEntinyToggle(
		builder,
		u"entiny/chat-list-sender-avatar"_q,
		tr::lng_entiny_chat_list_sender_avatar(),
		Config::ChatListSenderAvatar);
	AddEntinyToggle(
		builder,
		u"entiny/avatar-profile"_q,
		tr::lng_entiny_avatar_profile(),
		Config::AvatarOpensProfile);
	AddEntinyToggle(
		builder,
		u"entiny/avatar-skips-stories"_q,
		tr::lng_entiny_avatar_skips_stories(),
		Config::AvatarSkipsStories);
	builder.addSkip();
}

void BuildHome(SectionBuilder &builder) {
	const auto controller = builder.controller();
	const auto open = [=] {
		controller->show(Box(::Entiny::MenuOrder::OrderBox, ::Entiny::MenuOrder::Menu::Main));
	};

	builder.addSkip();
	builder.addSectionButton({
		.title = tr::lng_entiny_chats_list(),
		.targetSection = EntinyDialogsId(),
		.icon = { &st::entinyIconDialogs },
	});
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_online_dots());
	AddEntinyToggle(
		builder,
		u"entiny/hide-online-dots"_q,
		tr::lng_entiny_hide_online_dots(),
		Config::HideOnlineDots);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_mutual_contact_section());
	AddEntinyToggle(
		builder,
		u"entiny/show-mutual-contact-icon"_q,
		tr::lng_entiny_show_mutual_contact_icon(),
		Config::ShowMutualContactIcon);
	AddEntinyToggle(
		builder,
		u"entiny/show-mutual-contact-in-chats"_q,
		tr::lng_entiny_show_mutual_contact_in_chats(),
		Config::ShowMutualContactInChats,
		Config::ShowMutualContactIcon.value());
	AddEntinyToggle(
		builder,
		u"entiny/mutual-contact-icon-left"_q,
		tr::lng_entiny_mutual_contact_icon_left(),
		Config::MutualContactIconLeft,
		Config::ShowMutualContactIcon.value());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_menus());
	builder.addButton({
		.id = u"entiny/main-menu-order"_q,
		.title = tr::lng_entiny_side_menu(),
		.icon = { &st::entinyIconSideMenu },
		.onClick = open,
		.keywords = { u"menu"_q, u"reorder"_q, u"hide"_q },
	});
	builder.addSkip();
}

void BuildProfile(SectionBuilder &builder) {
	AddEntinyToggle(
		builder,
		u"entiny/developer-badges"_q,
		tr::lng_entiny_developer_badges(),
		Config::DeveloperBadges);
	const auto controller = builder.controller();
	const auto open = [=] {
		controller->show(Box(::Entiny::MenuOrder::OrderBox, ::Entiny::MenuOrder::Menu::Settings));
	};

	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_user_profile());
	AddEntinyToggle(
		builder,
		u"entiny/phone-country"_q,
		tr::lng_entiny_phone_country(),
		Config::PhoneCountry);
	AddEntinyOption(
		builder,
		u"entiny/chats-peer-id"_q,
		tr::lng_entiny_chats_peer_id(),
		::Info::Profile::kOptionShowPeerIdBelowAbout);
	AddEntinyToggle(
		builder,
		u"entiny/chats-datacenter"_q,
		tr::lng_entiny_show_datacenter(),
		Config::ShowDatacenter);
	AddEntinyToggle(
		builder,
		u"entiny/show-mutual-contacts"_q,
		tr::lng_entiny_show_mutual_contacts(),
		Config::ShowMutualContacts);
	AddEntinyToggle(
		builder,
		u"entiny/registration-date"_q,
		tr::lng_entiny_registration_date(),
		Config::ShowRegistrationDate);
	AddEntinyToggle(
		builder,
		u"entiny/linked-channel"_q,
		tr::lng_entiny_linked_channel(),
		Config::LinkedChannelInProfile);
	AddEntinyToggle(
		builder,
		u"entiny/open-by-id"_q,
		tr::lng_entiny_open_by_id(),
		Config::OpenById);
	AddEntinyToggle(
		builder,
		u"entiny/local-names"_q,
		tr::lng_entiny_local_names(),
		Config::LocalNames);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_menus());
	builder.addButton({
		.id = u"entiny/settings-rows-order"_q,
		.title = tr::lng_entiny_order_settings_rows(),
		.st = &st::settingsButtonNoIcon,
		.onClick = open,
		.keywords = { u"rows"_q, u"reorder"_q, u"hide"_q },
	});
	AddEntinyToggle(
		builder,
		u"entiny/profile-info-order"_q,
		tr::lng_entiny_profile_info_order_toggle(),
		Config::ProfileInfoOrder);
	builder.addButton({
		.id = u"entiny/profile-info-rows-order"_q,
		.title = tr::lng_entiny_profile_info_rows_order(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(
				::Entiny::MenuOrder::ProfileOrderBox,
				&controller->session()));
		},
		.keywords = { u"profile"_q, u"phone"_q, u"bio"_q, u"username"_q },
		.shown = Config::ProfileInfoOrder.value(),
	});
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_accounts());
	AddEntinyToggle(
		builder,
		u"entiny/multi-account"_q,
		tr::lng_entiny_multi_account(),
		Config::MultiAccount);
	AddEntinyToggle(
		builder,
		u"entiny/many-accounts-warning"_q,
		tr::lng_entiny_many_accounts_warning(),
		Config::ManyAccountsWarning);
	AddEntinyToggle(
		builder,
		u"entiny/force-wallet"_q,
		tr::lng_entiny_force_wallet(),
		Config::ForceWallet);
	builder.addSkip();
}

} // namespace Settings::EntinyPages

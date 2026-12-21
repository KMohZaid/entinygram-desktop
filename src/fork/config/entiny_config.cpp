#include "entiny/config/entiny_config.h"
#include "base/options.h"

#include "logs.h"
#include "settings.h"

#include <rpl/rpl.h>

#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QSaveFile>

namespace Entiny {
namespace {

[[nodiscard]] QString Path() {
	return cWorkingDir() + u"tdata/entiny_settings.json"_q;
}

[[nodiscard]] QJsonObject Read() {
	auto file = QFile(Path());
	return file.open(QIODevice::ReadOnly)
		? QJsonDocument::fromJson(file.readAll()).object()
		: QJsonObject();
}

[[nodiscard]] QJsonObject &Stored() {
	static auto result = Read();
	return result;
}

void Write() {
	auto file = QSaveFile(Path());
	const auto json = QJsonDocument(Stored()).toJson(QJsonDocument::Indented);
	if (!file.open(QIODevice::WriteOnly)
		|| (file.write(json) != json.size())
		|| !file.commit()) {
		LOG(("Entiny: Could not write '%1'.").arg(Path()));
	}
}

} // namespace

Toggle::Toggle(const char *key)
: _key(key)
, _value(false) {
}

bool Toggle::current() const {
	load();
	return _value.current();
}

rpl::producer<bool> Toggle::value() const {
	load();
	return _value.value();
}

rpl::producer<> Toggle::changes() const {
	load();
	return _value.changes() | rpl::to_empty;
}

void Toggle::set(bool value) {
	if (current() == value) {
		return;
	}
	const auto key = QString::fromLatin1(_key);
	if (value) {
		Stored().insert(key, true);
	} else {
		Stored().remove(key);
	}
	Write();
	_value = value;
}

void Toggle::load() const {
	if (!_loaded) {
		_loaded = true;
		_value = Stored().value(QString::fromLatin1(_key)).toBool();
	}
}

DeviceInfo StoredDeviceInfo() {
	const auto values = Stored().value(u"device_info"_q).toObject();
	return {
		.model = values.value(u"model"_q).toString().trimmed().left(64),
		.system = values.value(u"system"_q).toString().trimmed().left(64),
		.version = values.value(u"version"_q).toString().trimmed().left(32),
	};
}

void StoreDeviceInfo(const DeviceInfo &info) {
	const auto key = u"device_info"_q;
	if (info.model.isEmpty() && info.system.isEmpty() && info.version.isEmpty()) {
		Stored().remove(key);
	} else {
		Stored().insert(key, QJsonObject{
			{ u"model"_q, info.model },
			{ u"system"_q, info.system },
			{ u"version"_q, info.version },
		});
	}
	Write();
}

QJsonArray StoredList(const QString &key) {
	return Stored().value(key).toArray();
}

void StoreList(const QString &key, const QJsonArray &list) {
	if (list.isEmpty()) {
		Stored().remove(key);
	} else {
		Stored().insert(key, list);
	}
	Write();
}

namespace Config {

Toggle MergeMessages("merge_messages");
Toggle CleanMediaMetadata("clean_media_metadata");
Toggle SendPhotoAsSticker("send_photo_as_sticker");

Toggle ContactPresenceLog("contact_presence_log");

Toggle KeepRemovedChatMedia("keep_removed_chat_media");

Toggle HideGhostHeaderIndicator("hide_ghost_header_indicator");

Toggle GhostChatIndicators("ghost_chat_indicators");

Toggle MenuClearCache("menu_clear_cache");

Toggle ObserveReadTimes("observe_read_times");

Toggle MatchComposerTextSize("match_composer_text_size");

Toggle DisableRoundMirror("disable_round_mirror");
namespace {

auto StartChatCalendar = ChatCalendar::Telegram;
int StartChatTextSize = 0;
int StartMessageTimeSize = kDefaultMessageTimeSize;
bool StartSmallGifs = false;
int StartStickerSize = 0;

} // namespace

ChatCalendar SelectedChatCalendar() {
	const auto mode = Stored().value(u"chat_calendar"_q).toInt();
	return (mode == int(ChatCalendar::Persian)
		|| mode == int(ChatCalendar::IslamicCivil))
		? ChatCalendar(mode)
		: ChatCalendar::Telegram;
}

void SetChatCalendar(ChatCalendar calendar) {
	const auto key = u"chat_calendar"_q;
	if (calendar == ChatCalendar::Telegram) {
		Stored().remove(key);
	} else {
		Stored().insert(key, int(calendar));
	}
	Write();
}

void ReadStartupChatCalendar() {
	StartChatCalendar = SelectedChatCalendar();
}

ChatCalendar StartupChatCalendar() {
	return StartChatCalendar;
}

void ReadStartupChatTextSize() {
	StartChatTextSize = MessageTextSizeOffset();
	StartMessageTimeSize = MessageTimeSize();
}

void ReadStartupSmallGifs() {
	StartSmallGifs = SmallGifs.current();
}

void ReadStartupStickerSize() {
	StartStickerSize = base::options::value<int>("sticker-size");
}

int StartupChatTextSize() {
	return StartChatTextSize;
}

bool StartupSmallGifs() {
	return StartSmallGifs;
}

int StartupStickerSize() {
	return StartStickerSize;
}

Toggle ResendViewOnce("resend_view_once");

Toggle DeviceInfoEnabled("device_info_enabled");

Toggle BookmarksEnabled("bookmarks_enabled");

Toggle SendLinkPreviewMedia("send_link_preview_media");

Toggle TypingStatusSpoof("typing_status_spoof");

Toggle MenuRestartShortcut("menu_restart_shortcut");

Toggle DeveloperBadges("developer_badges");

Toggle InputActions("input_actions");

Toggle SelectionNoQuoteButton("selection_no_quote_button");

Toggle HideSendAs("hide_send_as");

Toggle HideBlockedMessages("hide_blocked_messages");

Toggle RoundedStickers("rounded_stickers");

Toggle HideReplyBackground("hide_reply_background");

Toggle SmallGifs("small_gifs");

Toggle FastFileUpload("fast_file_upload");

Toggle VoiceEnhance("voice_enhance");

Toggle MusicSleepTimer("music_sleep_timer");
Toggle StopSongAutoplayNext("stop_song_autoplay_next");
Toggle StopVoiceAutoplayNext("stop_voice_autoplay_next");
Toggle KeepScreenOnRecording("keep_screen_on_recording");

Toggle ShortMediaPosition("short_media_position");
Toggle TransferProgressText("transfer_progress_text");

Toggle HideAds("hide_ads");
Toggle HideSimilarChannels("hide_similar_channels");
Toggle HideGiftButton("hide_gift_button");
Toggle HideStories("hide_stories");
Toggle HidePremiumOffers("hide_premium_offers");
Toggle HideBirthdays("hide_birthdays");
Toggle HideGiftAuctions("hide_gift_auctions");
Toggle HideServerPromo("hide_server_promo");
Toggle HidePremiumBadge("hide_premium_badge");
Toggle GhostMode("ghost_mode_enabled");
Toggle GhostExcludeUsers("ghost_scope_exclude_users");
Toggle GhostExcludeGroups("ghost_scope_exclude_groups");
Toggle GhostExcludeChannels("ghost_scope_exclude_channels");
Toggle GhostHideReads("ghost_hide_read");
Toggle GhostHidePlayed("ghost_hide_voice_read");
Toggle GhostHideStoryViews("ghost_hide_story_read");
Toggle GhostHidePostViews("ghost_hide_post_views");
Toggle GhostHideTyping("ghost_hide_typing");
Toggle GhostHideOnline("ghost_hide_online");
Toggle AllowProtectedCopy("allow_protected_copy");
Toggle AllowProtectedForward("allow_protected_forward");
Toggle BypassGifRestrictions("bypass_gif_restrictions");
Toggle AllowScreenshots("allow_screenshots");
int MessageTimeSize() {
	const auto size = Stored().value(u"message_time_size"_q).toInt();
	return (size >= kMinMessageTimeSize && size <= kMaxMessageTimeSize)
		? size
		: kDefaultMessageTimeSize;
}

int StartupMessageTimeSize() {
	return StartMessageTimeSize;
}

void SetMessageTimeSize(int size) {
	if (size < kMinMessageTimeSize
		|| size > kMaxMessageTimeSize
		|| size == MessageTimeSize()) {
		return;
	}
	if (size == kDefaultMessageTimeSize) {
		Stored().remove(u"message_time_size"_q);
	} else {
		Stored().insert(u"message_time_size"_q, size);
	}
	Write();
}

int MessageTextSizeOffset() {
	const auto offset = Stored().value(u"message_text_size_offset"_q).toInt();
	return (offset >= -4 && offset <= 4 && offset % 2 == 0) ? offset : 0;
}

void SetMessageTextSizeOffset(int offset) {
	if (offset == MessageTextSizeOffset()) {
		return;
	}
	if (offset) {
		Stored().insert(u"message_text_size_offset"_q, offset);
	} else {
		Stored().remove(u"message_text_size_offset"_q);
	}
	Write();
}

Toggle ShowSeconds("show_seconds");
Toggle ExactCounts("exact_counts");
Toggle SkipLinkConfirm("skip_link_confirm");
Toggle HideGreetingSticker("hide_greeting_sticker");
Toggle NoLinkPreviews("no_link_previews");
Toggle HideShareButton("hide_share_button");
Toggle HideChannelBottomBar("hide_channel_bottom_bar");
Toggle HideReactions("hide_reactions");
Toggle HideReactionBadges("hide_reaction_badges");
Toggle ShowSpoilers("show_spoilers");
Toggle HideChatPreview("hide_chat_preview");
Toggle IosChatList("ios_chat_list");
Toggle ConfirmSendStickers("confirm_send_sticker");
Toggle ConfirmSendGifs("confirm_send_gif");
Toggle ConfirmSendVoice("confirm_send_voice");
Toggle GhostSilentSend("ghost_silent_send");
Toggle SilentSignUp("silent_sign_up");
Toggle HideProxySponsor("hide_proxy_sponsor_chat");
Toggle HideBusinessBotBanner("hide_business_bot_banner");
Toggle HideCallRating("disable_call_rating");
Toggle HideGiftEntries("hide_profile_gift_button");
Toggle HideAvatarGifts("hide_gifts_around_avatar");
Toggle HideGiftsTab("hide_profile_gifts_tab");
Toggle HideGiftMessages("hide_gift_cards_in_chat");
Toggle HideStarsRating("hide_stars_rating");
Toggle HideProfileColors("hide_profile_colorful_background");
Toggle HideProfileIcons("hide_profile_icons");
Toggle HideOnlineDots("hide_online_dots");
Toggle ShowDatacenter("show_profile_dc");
Toggle BellInChatMenu("bell_in_chat_menu");
Toggle AddToFolderInChat("add_to_folder_in_chat");
Toggle GroupEntinyChatActions("group_entiny_chat_actions");
Toggle ChatMenuOrder("chat_menu_order");
Toggle JumpToDiscussion("jump_to_discussion");
Toggle SaveSelectedMedia("save_selected_media");
Toggle DisableSetReactions("disable_set_reactions");
Toggle InstantReadReactions("instant_read_reactions");
Toggle LocalHideMessage("local_hide_message");
Toggle ShowMutualContacts("show_mutual_contacts");
Toggle ShowMutualContactIcon("show_mutual_contact_icon");
Toggle ShowMutualContactInChats("show_mutual_contact_in_chats");
Toggle MutualContactIconLeft("mutual_contact_icon_left");
Toggle SaveViewOnce("save_view_once_media");
Toggle AvatarSkipsStories("avatar_skips_stories");
Toggle ShowRegistrationDate("show_registration_date");
Toggle HideStoryEntries("hide_profile_story_button");
Toggle HideLiveButtons("hide_profile_live_actions_button");
Toggle HideSimilarTab("hide_similar_channels_tab");
Toggle HidePsaPromo("hide_psa_promo_chat");
Toggle HidePremiumStickers("hide_premium_stickers");
Toggle HideCaptionLimitUpsell("hide_caption_limit_upsell");
Toggle HideEmojiPremiumUpsell("hide_emoji_premium_upsell");
Toggle HideVerificationBadge("hide_verification_badge");
Toggle PeekViewOnce("peek_view_once");
Toggle AutoSaveOneTime("auto_save_one_time");
Toggle SaveAnyStory("save_any_story");
Toggle QuoteProtected("quote_protected");
Toggle KeepDeletedMessages("keep_deleted_messages");
Toggle KeepRemovedChats("keep_removed_chats");
Toggle KeepArchivedMedia("keep_archived_media");
Toggle KeepEditHistory("keep_edit_history");
Toggle GhostStoryAlert("ghost_story_alert");
Toggle GhostReadOnSend("ghost_read_on_send");
Toggle StripTracking("strip_tracking");
Toggle ConfirmNonMemberReaction("confirm_non_member_reaction");
Toggle HidePaidReactionButton("hide_paid_reaction_button");
Toggle HideTrendingEmoji("hide_trending_emoji");
Toggle HideTrendingStickers("hide_trending_stickers");
Toggle HideCallAction("hide_call_action");
Toggle StreamerMode("streamer_mode");
Toggle InstantNotifications("instant_notifications");
Toggle NoCloudDrafts("no_cloud_drafts");
Toggle HideBotMenu("hide_bot_menu_button");
Toggle DisableChatThemes("disable_chat_themes");
Toggle HideFolderCounters("hide_folder_counters");
Toggle ChatListSenderAvatar("chat_list_sender_avatar");
Toggle HideHashtagSuggestions("hide_hashtag_suggestions");
Toggle HideStoriesTab("hide_profile_stories_tab");
Toggle FreeChatTranslation("free_chat_translation");
Toggle GoogleTranslation("google_translation");

bool ExternalHttpAllowed() {
	return Stored().value(u"external_http_allowed"_q).toBool(GoogleTranslation.current());
}

void SetExternalHttpAllowed(bool allowed) {
	Stored().insert(u"external_http_allowed"_q, allowed);
	Write();
}
Toggle LocalPremium("local_premium");
Toggle LocalCustomEmoji("local_custom_emoji");
Toggle LocalNames("local_names");
Toggle SaveUserInfo("save_user_info");
Toggle LocalReactions("local_reactions");
Toggle RegexClean("regex_clean");
Toggle TranslateOnSend("translate_on_send");
Toggle InputTranslate("input_translate");
Toggle DesktopPlugins("desktop_plugins");
Toggle TranslationGlossary("translation_glossary");
Toggle TranslateChatControls("translate_chat_controls");
Toggle ZalgoFilter("zalgo_filter");
Toggle UnlimitedFavoriteStickers("unlimited_favorite_stickers");
Toggle ShowSensitiveMedia("show_sensitive_media");
Toggle MessageDetails("message_details");
Toggle MessageCalculator("message_calculator");
Toggle PhoneCountry("phone_country");
Toggle MessageInsights("message_insights");
Toggle HideReactionAnimation("hide_reactions_entry");
Toggle ShowEditTime("show_edit_time");
Toggle CompactEdited("compact_edited");
Toggle ShowMediaSize("show_media_size");
Toggle ForceWallet("force_wallet");
Toggle ManyAccountsWarning("many_accounts_warning");
Toggle MultiAccount("multi_account");
Toggle NoForwardSelectionCap("no_forward_selection_cap");
Toggle NoForwardLimit("no_forward_limit");
Toggle ShowForwardTime("show_forward_time");
Toggle HideRichEditorButton("hide_rich_editor_button");
Toggle MentionSeparator("mention_separator_comma");
Toggle MentionSeparatorBots("mention_separator_bots");
Toggle UnreadChatsFirst("unread_chats_first");
Toggle UnreadChatsAlphabetical("unread_chats_alphabetical");
Toggle ShowEditHistoryDiff("show_edit_history_diff");
Toggle HideChatTitlePhone("disable_chat_title_phone");
Toggle LinkedChannelInProfile("linked_channel_in_profile");
Toggle OpenById("open_by_user_id");
Toggle ProfileInfoOrder("profile_info_order");
Toggle CreateAsSupergroup("create_as_supergroup");
Toggle JumpToBeginning("jump_to_beginning");
Toggle SavedMediaDate("saved_media_date");
Toggle PinnedJumpReturn("pinned_jump_return");
Toggle HidePinnedForever("hide_pinned_forever");
Toggle GhostMenuSwitch("ghost_menu_switch");
Toggle GhostChatOverrides("ghost_chat_overrides");
Toggle ProxyCleanup("proxy_cleanup");
Toggle ProxyConnectChoice("proxy_connect_choice");
Toggle ProxyAggressiveRotation("proxy_aggressive_rotation");
Toggle SaveStickers("save_stickers");
Toggle StickerPackZip("sticker_pack_zip");
Toggle AvatarOpensProfile("avatar_opens_profile");
Toggle CrashReport("crash_report");
Toggle CrashRestart("crash_restart");
Toggle RememberLastSeen("remember_last_seen");
Toggle LocalMessageEdit("local_message_edit");
Toggle ShadowBan("shadow_ban");
Toggle HiddenForumTopics("hidden_forum_topics");
Toggle CustomAppFont("custom_app_font");
Toggle CustomMonospaceFont("custom_monospace_font");

QString CustomAppFontPath() {
	return Stored().value(u"custom_app_font_path"_q).toString().trimmed();
}

void SetCustomAppFontPath(const QString &path) {
	const auto key = u"custom_app_font_path"_q;
	const auto trimmed = path.trimmed();
	if (trimmed.isEmpty()) {
		Stored().remove(key);
	} else {
		Stored().insert(key, trimmed);
	}
	Write();
}

QString CustomMonospaceFontPath() {
	return Stored().value(u"custom_monospace_font_path"_q).toString().trimmed();
}

void SetCustomMonospaceFontPath(const QString &path) {
	const auto key = u"custom_monospace_font_path"_q;
	const auto trimmed = path.trimmed();
	if (trimmed.isEmpty()) {
		Stored().remove(key);
	} else {
		Stored().insert(key, trimmed);
	}
	Write();
}

} // namespace Config
} // namespace Entiny

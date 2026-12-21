#include "entiny/settings/entiny_page_builders.h"

#include "base/options.h"
#include "chat_helpers/stickers_list_widget.h"
#include "entiny/config/entiny_config.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "lang/lang_keys.h"
#include "media/player/media_player_instance.h"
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

void BuildMedia(SectionBuilder &builder) {
	AddEntinyToggle(builder, u"entiny/clean-media-metadata"_q, tr::lng_entiny_clean_media_metadata(), ::Entiny::Config::CleanMediaMetadata);
	AddEntinyToggle(
		builder,
		u"entiny/send-photo-as-sticker-enabled"_q,
		tr::lng_entiny_send_photo_as_sticker_enabled(),
		Config::SendPhotoAsSticker);
	AddEntinyToggle(
		builder,
		u"entiny/disable-round-mirror"_q,
		tr::lng_entiny_disable_round_mirror(),
		Config::DisableRoundMirror);
	AddEntinyToggle(
		builder,
		u"entiny/rounded-stickers"_q,
		tr::lng_entiny_rounded_stickers(),
		Config::RoundedStickers);
	AddEntinyToggle(
		builder,
		u"entiny/small-gifs"_q,
		tr::lng_entiny_small_gifs(),
		Config::SmallGifs);
	AddEntinyToggle(
		builder,
		u"entiny/fast-file-upload"_q,
		tr::lng_entiny_fast_file_upload(),
		Config::FastFileUpload);
	AddEntinyToggle(
		builder,
		u"entiny/voice-enhance"_q,
		tr::lng_entiny_voice_enhance(),
		Config::VoiceEnhance);
	AddEntinyToggle(
		builder,
		u"entiny/keep-screen-on-recording"_q,
		tr::lng_entiny_keep_screen_on_recording(),
		Config::KeepScreenOnRecording);
	AddEntinyToggle(
		builder,
		u"entiny/music-sleep-timer"_q,
		tr::lng_entiny_music_sleep_timer(),
		Config::MusicSleepTimer);
	AddEntinyToggle(
		builder,
		u"entiny/short-media-position"_q,
		tr::lng_entiny_short_media_position(),
		Config::ShortMediaPosition);
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_autoplay());
	AddEntinyOption(
		builder,
		u"entiny/chats-stop-autoplay"_q,
		tr::lng_entiny_chats_stop_autoplay(),
		::Media::Player::kOptionDisableAutoplayNext);
	AddEntinyToggle(
		builder,
		u"entiny/stop-voice-autoplay-next"_q,
		tr::lng_entiny_stop_voice_autoplay_next(),
		Config::StopVoiceAutoplayNext);
	AddEntinyToggle(
		builder,
		u"entiny/stop-song-autoplay-next"_q,
		tr::lng_entiny_stop_song_autoplay_next(),
		Config::StopSongAutoplayNext);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_media_saving());
	AddEntinyToggle(
		builder,
		u"entiny/save-selected-media"_q,
		tr::lng_entiny_save_selected_media(),
		Config::SaveSelectedMedia);
	AddEntinyToggle(
		builder,
		u"entiny/transfer-progress-text"_q,
		tr::lng_entiny_transfer_progress_text(),
		Config::TransferProgressText);
	AddEntinyToggle(
		builder,
		u"entiny/saved-media-date"_q,
		tr::lng_entiny_saved_media_date(),
		Config::SavedMediaDate);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_stickers());
	const auto controller = builder.controller();
	builder.addButton({
		.id = u"entiny/sticker-size"_q,
		.title = tr::lng_entiny_sticker_size(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([](not_null<Ui::GenericBox*> box) {
				static const auto sizes = std::array{ 0, 80, 120, 160 };
				auto &option = base::options::lookup<int>("sticker-size");
				const auto index = std::ranges::find(sizes, option.value());
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_sticker_size(),
					.options = {
						tr::lng_entiny_message_text_default(tr::now),
						u"80"_q,
						u"120"_q,
						u"160"_q,
					},
					.initialSelection = (index == sizes.end())
						? -1
						: int(index - sizes.begin()),
					.callback = [](int value) {
						base::options::lookup<int>("sticker-size").set(sizes[value]);
					},
				});
			}));
		},
	});
	AddEntinyToggle(
		builder,
		u"entiny/sticker-pack-zip"_q,
		tr::lng_entiny_sticker_pack_zip(),
		Config::StickerPackZip);
	AddEntinyToggle(
		builder,
		u"entiny/save-stickers"_q,
		tr::lng_entiny_save_stickers(),
		Config::SaveStickers);
	AddEntinyOption(
		builder,
		u"entiny/unlimited-recent-stickers"_q,
		tr::lng_entiny_unlimited_recent_stickers(),
		ChatHelpers::kOptionUnlimitedRecentStickers);
	builder.addSkip();
}

} // namespace Settings::EntinyPages

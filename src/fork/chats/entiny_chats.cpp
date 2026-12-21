#include "entiny/chats/entiny_chats.h"

#include "base/unixtime.h"
#include "data/data_photo.h"
#include "entiny/config/entiny_config.h"
#include "history/view/history_view_element.h"
#include "lang/lang_instance.h"
#include "lang/lang_keys.h"
#include "lang/lang_tag.h"
#include "ui/painter.h"
#include "ui/text/custom_emoji_helper.h"
#include "ui/text/format_values.h"
#include "styles/style_basic.h"
#include "styles/style_chat.h"
#include "styles/style_menu_icons.h"

#include <QtCore/QCalendar>
#include <QtCore/QDateTime>
#include <QtCore/QLocale>

namespace Entiny::Chats {

bool UsesChatCalendar(HistoryView::Context context) {
	using Context = HistoryView::Context;
	return (Config::StartupChatCalendar() != Config::ChatCalendar::Telegram)
		&& (context == Context::History
			|| context == Context::Replies
			|| context == Context::Monoforum
			|| context == Context::ScheduledTopic);
}

QString CalendarDate(QDate date, Config::ChatCalendar mode) {
	using Mode = Config::ChatCalendar;
	if (mode == Mode::Telegram) {
		return langDayOfMonthFull(date);
	}
	static const auto persian = QCalendar(u"Persian"_q);
	static const auto islamic = QCalendar(u"islamic-civil"_q);
	const auto &calendar = (mode == Mode::Persian) ? persian : islamic;
	if (!calendar.isValid() || !date.isValid()) {
		return {};
	}
	const auto locale = QLocale(
		Lang::GetInstance().cloudLangCode(Lang::Pack::Current));
	return locale.toString(date, u"d MMM yyyy", calendar);
}

QString FormatChatDate(QDate date) {
	const auto text = CalendarDate(date, Config::StartupChatCalendar());
	return text.isEmpty() ? langDayOfMonthFull(date) : text;
}

QString FormatTime(QTime time) {
	const auto locale = QLocale();
	if (!Config::ShowSeconds.current()) {
		return locale.toString(time, QLocale::ShortFormat);
	}
	auto format = locale.timeFormat(QLocale::ShortFormat);
	if (!format.contains(u"ss"_q)) {
		format.replace(u"mm"_q, u"mm:ss"_q);
	}
	return locale.toString(time, format);
}

QString FormatCount(int64 count) {
	return Config::ExactCounts.current()
		? Lang::FormatCountDecimal(count)
		: Lang::FormatCountToShort(count).string;
}

TextWithEntities CompactEditMark(Ui::Text::CustomEmojiHelper &helper) {
	const auto ratio = style::DevicePixelRatio();
	const auto side = style::ConvertScale(11);
	auto image = st::menuIconEdit.instance(QColor(255, 255, 255)).scaled(
		side * ratio,
		side * ratio,
		Qt::KeepAspectRatio,
		Qt::SmoothTransformation);
	image.setDevicePixelRatio(ratio);
	return helper.image({
		.image = std::move(image),
		.margin = QMargins(0, (st::emojiSize - side) / 2, 0, 0),
		.textColor = true,
	});
}

TextWithEntities WithForwardTime(
		TextWithEntities header,
		TimeId original,
		TimeId shown) {
	if (!original || !Config::ShowForwardTime.current()) {
		return header;
	}
	const auto sent = base::unixtime::parse(original);
	header.append(u" • "_q);
	if (sent.date() != base::unixtime::parse(shown).date()) {
		const auto date = QLocale().toString(
			sent.date(),
			QLocale::ShortFormat);
		header.append(date).append(QChar(' '));
	}
	header.append(FormatTime(sent.time()));
	return header;
}

bool SkipsLinkConfirmation() {
	return Config::SkipLinkConfirm.current();
}

bool HidesGreetingSticker() {
	return Config::HideGreetingSticker.current();
}

void DrawMediaSize(Painter &p, const QRect &geometry, const PhotoData *photo) {
	if (!Config::ShowMediaSize.current() || geometry.width() < 96) {
		return;
	}
	const auto size = photo->uploading()
		? photo->uploadingData->size
		: photo->imageByteSize(Data::PhotoSize::Large);
	if (size <= 0) {
		return;
	}
	const auto text = Ui::FormatSizeText(size);
	const auto font = st::msgDateFont;
	const auto badge = QRect(
		geometry.x() + 8,
		geometry.y() + 8,
		font->width(text) + 12,
		font->height + 6);
	p.save();
	{
		PainterHighQualityEnabler highQuality(p);
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(0, 0, 0, 102));
		p.drawRoundedRect(badge, badge.height() / 2., badge.height() / 2.);
		p.setFont(font);
		p.setPen(Qt::white);
		p.drawText(badge, Qt::AlignCenter, text);
	}
	p.restore();
}

bool DisablesLinkPreviews() {
	return Config::NoLinkPreviews.current();
}

} // namespace Entiny::Chats

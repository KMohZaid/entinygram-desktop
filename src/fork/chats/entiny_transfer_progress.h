#pragma once

#include "data/data_document.h"
#include "data/data_photo.h"
#include "entiny/chats/entiny_media_status.h"
#include "entiny/config/entiny_config.h"
#include "history/history_item.h"
#include "history/view/history_view_element.h"
#include "lang/lang_keys.h"
#include "ui/cached_round_corners.h"
#include "ui/chat/chat_style.h"
#include "ui/painter.h"
#include "ui/text/format_values.h"
#include "styles/style_chat.h"
#include "styles/style_chat_style.h"

#include <algorithm>
#include <type_traits>

namespace Entiny::Chats {

template <typename Payload>
[[nodiscard]] QString MediaTransferProgressText(
		HistoryView::Context context,
		not_null<const HistoryItem*> item,
		not_null<Payload*> data) {
	if (!Config::TransferProgressText.current()) {
		return {};
	}
	const auto media = MediaForStatus(context, item);
	if (!media) {
		return {};
	}
	if constexpr (std::is_same_v<Payload, PhotoData>) {
		if (media->photo() != data.get() || data->extendedMediaPreview()) {
			return {};
		}
	} else {
		static_assert(std::is_same_v<Payload, DocumentData>);
		if (media->document() != data.get()
			|| data->forbidsFileSave()
			|| data->storyMedia()
			|| data->isVideoMessage()
			|| (!data->isVideoFile() && !data->isAnimation())) {
			return {};
		}
	}

	const auto upload = data->uploadingData.get();
	if (upload
		&& (!item->out()
			|| (!item->isSending() && !item->isEditingMedia())
			|| upload->preparing
			|| upload->waitingForAlbum)) {
		return {};
	}
	const auto total = upload ? upload->size : data->entinyActiveFullDownloadSize();
	if (total <= 0) {
		return {};
	}
	const auto ready = upload ? upload->offset : data->loadOffset();
	if (ready < 0 || ready >= total) {
		return {};
	}
	const auto percent = std::min(int((100. * ready) / total), 99);
	return tr::lng_entiny_transfer_progress_value(
		tr::now,
		lt_percent,
		QString::number(percent),
		lt_progress,
		Ui::FormatDownloadText(ready, total));
}

template <typename Payload>
void PaintMediaTransferProgress(
		Painter &p,
		const Ui::ChatPaintContext &paint,
		HistoryView::Context context,
		not_null<const HistoryItem*> item,
		not_null<Payload*> data,
		const QRect &tile,
		const QRect &control) {
	if (paint.skipDrawingParts != Ui::ChatPaintContext::SkipDrawingParts::None) {
		return;
	}
	const auto text = MediaTransferProgressText(context, item, data);
	if (text.isEmpty()) {
		return;
	}
	const auto &font = st::msgDateFont;
	const auto padding = st::msgDateImgPadding;
	const auto gap = st::msgDateImgDelta;
	const auto w = font->width(text) + 2 * padding.x();
	const auto h = font->height + 2 * padding.y();
	const auto rect = QRect(
		control.x() + (control.width() - w) / 2,
		control.bottom() + 1 + gap,
		w,
		h);
	const auto available = tile.adjusted(gap, gap, -gap, -h - gap);
	if (!available.isValid() || !available.contains(rect)) {
		return;
	}
	const auto image = paint.imageStyle();
	p.save();
	p.setClipRect(rect, Qt::IntersectClip);
	Ui::FillRoundRect(p, rect, image->msgDateImgBg, image->msgDateImgBgCorners);
	p.setFont(font);
	p.setPen(paint.st->msgDateImgFg());
	p.drawText(rect, Qt::AlignCenter, text);
	p.restore();
}

} // namespace Entiny::Chats

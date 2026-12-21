#pragma once

#include "data/data_document.h"
#include "entiny/chats/entiny_local_hide.h"
#include "entiny/config/entiny_config.h"
#include "entiny/restrictions/entiny_restrictions.h"
#include "history/history_item.h"
#include "history/history_item_components.h"
#include "history/view/history_view_element.h"
#include "ui/text/format_values.h"
#include "styles/style_basic.h"
#include "styles/style_chat.h"

namespace Entiny::Chats {

[[nodiscard]] inline const Data::Media *MediaForStatus(
		HistoryView::Context context,
		not_null<const HistoryItem*> item) {
	using HistoryView::Context;
	if (context != Context::History
		&& context != Context::Replies
		&& context != Context::Monoforum
		&& context != Context::SavedSublist) {
		return nullptr;
	}

	const auto media = item->media();
	if (!item->isHistoryEntry()
		|| item->isService()
		|| item->isFakeHistoryItem()
		|| item->isEphemeral()
		|| item->isSponsored()
		|| item->entinyDeleted
		|| item->hasFailed()
		|| item->ttlDestroyAt()
		|| item->paidType() != PaidPostType::None
		|| item->starsPaid()
		|| Restrictions::IsCopyRestricted(item.get())
		|| item->Get<HistoryMessageRestrictions>()
		|| item->isMediaSensitive()
		|| item->hasPossibleRestrictions()
		|| !media
		|| media->invoice()
		|| media->storyId()
		|| media->ttlSeconds()
		|| media->hasSpoiler()) {
		return nullptr;
	}
	return media;
}

[[nodiscard]] inline QString LoadedVoiceStatus(
		not_null<const HistoryView::Element*> parent,
		not_null<const HistoryItem*> item,
		not_null<const DocumentData*> document,
		int availableWidth) {
	if (!Config::ShowMediaSize.current()
		|| !document->isVoiceMessage()
		|| !document->hasDuration()
		|| document->size <= 0
		|| document->forbidsFileSave()
		|| document->storyMedia()
		|| parent->data().get() != item.get()
		|| !item->isRegular()
		|| item->isSending()
		|| item->isEditingMedia()
		|| LocalHide::IsHidden(item)
		|| LocalHide::IsBlockedInGroup(item)) {
		return {};
	}
	const auto media = MediaForStatus(parent->context(), item);
	if (!media || media->document() != document.get()) {
		return {};
	}
	const auto unread = item->isUnreadMedia()
		? st::mediaUnreadSkip + st::mediaUnreadSize
		: 0;
	const auto space = availableWidth - parent->skipBlockWidth() - unread;
	if (space <= 0) {
		return {};
	}
	const auto text = Ui::FormatDurationAndSizeText(
		document->duration() / 1000,
		document->size);
	return (st::normalFont->width(text) <= space) ? text : QString();
}

} // namespace Entiny::Chats

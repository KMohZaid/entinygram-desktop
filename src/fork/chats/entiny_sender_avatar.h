#pragma once

#include "data/data_user.h"
#include "entiny/chats/entiny_local_hide.h"
#include "entiny/config/entiny_config.h"
#include "entiny/previews/entiny_previews.h"
#include "history/history.h"
#include "history/history_item.h"
#include "ui/style/style_core_direction.h"
#include "ui/style/style_core_scale.h"

#include <algorithm>

namespace Entiny::SenderAvatar {

[[nodiscard]] inline const HistoryItem *PreviewItem(const History *history) {
	if (!history
		|| !Config::ChatListSenderAvatar.current()
		|| Previews::Hidden()
		|| Config::StreamerMode.current()
		|| style::RightToLeft()) {
		return nullptr;
	}
	const auto peer = history->peer;
	if ((!peer->isChat() && !peer->isMegagroup())
		|| peer->isForum()
		|| peer->isMonoforum()
		|| !peer->allowsForwarding()
		|| peer->hasSensitiveContent()) {
		return nullptr;
	}
	const auto item = history->chatListPreviewMessage();
	if (!item
		|| item->history().get() != history
		|| item->out()
		|| !item->isRegular()
		|| item->isService()
		|| item->isEmpty()
		|| item->isPostHidingAuthor()
		|| item->isFakeHistoryItem()
		|| item->entinyDeleted
		|| item->displayHiddenSenderInfo()
		|| item->ttlDestroyAt()
		|| item->paidType() != PaidPostType::None
		|| item->starsPaid()
		|| item->forbidsForward()
		|| LocalHide::IsHidden(item)
		|| LocalHide::IsBlockedInGroup(item)
		|| item->isMediaSensitive()
		|| item->hasPossibleRestrictions()) {
		return nullptr;
	}
	const auto sender = item->from()->asUser();
	if (!sender
		|| sender->isSelf()
		|| sender->isInaccessible()
		|| item->displayFrom() != sender) {
		return nullptr;
	}
	if (const auto media = item->media(); media
		&& (media->hasSpoiler() || media->ttlSeconds() || media->invoice())) {
		return nullptr;
	}
	const auto &entities = item->originalText().entities;
	return std::ranges::any_of(entities, [](const EntityInText &entity) {
		return entity.type() == EntityType::Spoiler;
	}) ? nullptr : item;
}

inline void Paint(
		QPainter &p,
		Ui::PeerUserpicView &view,
		not_null<PeerData*> sender,
		QRect &preview) {
	const auto size = std::min(preview.height(), style::ConvertScale(16));
	const auto skip = size + style::ConvertScale(4);
	if (size <= 0 || preview.width() < skip + style::ConvertScale(48)) {
		return;
	}
	sender->paintUserpic(
		p,
		view,
		preview.x(),
		preview.y() + (preview.height() - size) / 2,
		size,
		true);
	preview.setLeft(preview.left() + skip);
}

} // namespace Entiny::SenderAvatar

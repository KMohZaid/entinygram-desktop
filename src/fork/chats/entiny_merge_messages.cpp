#include "entiny/chats/entiny_merge_messages.h"

#include "api/api_editing.h"
#include "apiwrap.h"
#include "base/unixtime.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "entiny/config/entiny_config.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/history_item_components.h"
#include "main/main_session.h"
#include "mtproto/facade.h"

namespace Entiny {

struct MergeBatch {
	TextWithEntities combined;
	std::vector<Api::MessageToSend> parts;
	size_t delivered = 0;
};

namespace {

HistoryItem *MergeTarget(History *history) {
	if (!history || !Config::MergeMessages.current()) {
		return nullptr;
	}
	const auto peer = history->peer;
	const auto user = peer->asUser();
	if (peer->isBroadcast() || peer->isBot() || peer->isMonoforum()
		|| peer->isForum() || peer->starsPerMessage()
		|| (user && user->isSupport())
		|| history->session().mtp().dcstate() != MTP::ConnectedState) {
		return nullptr;
	}
	const auto item = history->lastMessage();
	const auto now = base::unixtime::now();
	if (!item || !item->isRegular() || !IsServerMsgId(item->id)
		|| !item->out() || !item->from()->isSelf() || item->isPost()
		|| item->media() || item->richPage() || item->viaBot()
		|| item->Has<HistoryMessageForwarded>() || item->replyTo()
		|| item->originalText().empty()
		|| item->date() > now
		|| now - std::max(item->date(), item->entinyMergedAt) > 120
		|| !item->allowsEdit(now)) {
		return nullptr;
	}
	return item;
}

void SendBatch(
		not_null<HistoryItem*> item,
		const std::shared_ptr<MergeBatch> &batch) {
	const auto id = item->fullId();
	const auto session = &item->history()->session();
	const auto count = batch->parts.size();
	const auto delivered = batch->delivered;
	const auto sent = batch->combined.text;
	const auto finish = [=](bool success) {
		const auto current = session->data().message(id);
		if (current && current->entinyMergeBatch == batch) {
			if (success) {
				batch->delivered = count;
				current->entinyMergedAt = base::unixtime::now();
				if (count < batch->parts.size()
					&& current->originalText().text == sent
					&& MergeTarget(current->history()) == current) {
					SendBatch(current, batch);
					return;
				}
			}
			current->entinyMergeBatch = nullptr;
		}
		const auto history = session->data().historyLoaded(id.peer);
		if (!history) {
			return;
		}
		for (auto i = success ? count : delivered; i < batch->parts.size(); ++i) {
			auto retry = batch->parts[i];
			retry.action.history = history;
			retry.action.clearDraft = false;
			retry.entinyTypedText = false;
			session->api().sendMessage(std::move(retry));
		}
	};
	Api::EditTextMessage(
		item,
		batch->combined,
		{ .removed = true },
		{},
		[=](mtpRequestId) { finish(true); },
		[=](const QString &error, mtpRequestId) {
			finish(error == u"MESSAGE_NOT_MODIFIED"_q);
		},
		false);
}

}

bool CanMergeMessages(History *history) {
	return MergeTarget(history) != nullptr;
}

bool TryMergeMessages(
		const Api::MessageToSend &message,
		const TextWithEntities &text,
		int limit) {
	if (!Config::MergeMessages.current()) {
		return false;
	}
	const auto &action = message.action;
	auto options = action.options;
	if (options.sendAs && options.sendAs->isSelf()) {
		options.sendAs = nullptr;
	}
	if (options != Api::SendOptions() || action.replyTo
		|| action.replyTo.topicRootId || action.replaceMediaOf
		|| !message.webPage.url.isEmpty() || message.webPage.id
		|| text.text.trimmed().isEmpty()) {
		return false;
	}
	const auto history = action.history;
	const auto item = MergeTarget(history);
	if (!item) {
		return false;
	}
	auto batch = item->entinyMergeBatch;
	const auto &previous = batch ? batch->combined : item->originalText();
	if (previous.text.size() + 1 + text.text.size() > limit
		|| previous.entities.size() + text.entities.size() > 100) {
		return false;
	}
	if (!batch) {
		batch = item->entinyMergeBatch = std::make_shared<MergeBatch>();
		batch->combined = previous;
	}
	batch->combined.append(QChar('\n')).append(text);
	batch->parts.push_back(message);
	if (batch->parts.size() == 1) {
		SendBatch(item, batch);
	}
	if (action.clearDraft) {
		history->session().api().saveDraftToCloudDelayed(history);
	}
	return true;
}

}

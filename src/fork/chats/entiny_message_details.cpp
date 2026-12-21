#include "entiny/chats/entiny_message_details.h"
#include "data/data_user.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"

#include "base/unixtime.h"
#include "data/data_document.h"
#include "data/data_media_types.h"
#include "data/data_peer.h"
#include "data/data_photo.h"
#include "data/data_session.h"
#include "entiny/chats/entiny_local_hide.h"
#include "entiny/config/entiny_config.h"
#include "entiny/restrictions/entiny_restrictions.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/history_item_components.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/layers/generic_box.h"
#include "ui/text/format_values.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/popup_menu.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"

#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>

#include <deque>
#include <set>

namespace Entiny::MessageDetails {
namespace {

constexpr auto kMaxReadRanges = 2048;

struct ReadRange {
	PeerId peer;
	MsgId from;
	MsgId to;
	TimeId time;
};

const auto kReadFile = u"observed_read_times"_q;
constexpr auto kSaveReadDelay = 60 * crl::time(1000);
using ReadRanges = std::deque<ReadRange>;

ReadRanges DeserializeReads(QByteArray bytes) {
	auto result = ReadRanges();
	auto stream = QDataStream(std::move(bytes));
	stream.setVersion(QDataStream::Qt_5_1);
	auto version = quint32();
	auto count = quint32();
	stream >> version >> count;
	if (version != 1 || count > kMaxReadRanges) {
		return result;
	}
	for (auto i = quint32(); i != count; ++i) {
		auto peer = quint64();
		auto from = qint64();
		auto to = qint64();
		auto time = qint32();
		stream >> peer >> from >> to >> time;
		if (stream.status() != QDataStream::Ok) {
			break;
		}
		if (peer && from < to && IsServerMsgId(MsgId(to))) {
			result.push_back({ DeserializePeerId(peer), MsgId(from), MsgId(to), time });
		}
	}
	return result;
}

QByteArray SerializeReads(const ReadRanges &ranges) {
	auto bytes = QByteArray();
	auto stream = QDataStream(&bytes, QIODevice::WriteOnly);
	stream.setVersion(QDataStream::Qt_5_1);
	stream << quint32(1) << quint32(ranges.size());
	for (const auto &range : ranges) {
		stream << SerializePeerId(range.peer)
			<< qint64(range.from.bare) << qint64(range.to.bare) << qint32(range.time);
	}
	return bytes;
}

struct ReadStore : base::has_weak_ptr {
	explicit ReadStore(not_null<Main::Session*> session)
	: local(session->local())
	, timer([this] { flush(); }) {
		Config::ObserveReadTimes.value() | rpl::on_next([=](bool enabled) {
			if (enabled) {
				load();
			} else {
				++revision;
				timer.cancel();
				ranges.clear();
				cleared.clear();
				ready = false;
				dirty = false;
				pending = false;
				Vault::Remove(local, kReadFile);
			}
		}, lifetime);
	}

	void load() {
		const auto token = ++revision;
		auto read = Vault::PrepareRead(local, kReadFile);
		crl::async([weak = base::make_weak(this), token, read = std::move(read)] {
			auto content = DeserializeReads(read());
			crl::on_main([weak, token, content = std::move(content)]() mutable {
				if (const auto strong = weak.get(); strong && strong->revision == token) {
					strong->merge(std::move(content));
					if (strong->dirty) {
						strong->timer.callOnce(kSaveReadDelay);
					}
				}
			});
		});
	}

	void merge(ReadRanges content) {
		std::erase_if(content, [&](const ReadRange &range) { return cleared.contains(range.peer); });
		content.insert(content.end(), ranges.begin(), ranges.end());
		ranges = std::move(content);
		while (ranges.size() > kMaxReadRanges) {
			ranges.pop_front();
		}
		cleared.clear();
		ready = true;
	}

	void add(ReadRange range) {
		if (ranges.size() >= kMaxReadRanges) {
			ranges.pop_front();
		}
		ranges.push_back(range);
		dirty = true;
		if (ready && !timer.isActive()) {
			timer.callOnce(kSaveReadDelay);
		}
	}

	void forget(PeerId peer) {
		if (!ready) {
			cleared.insert(peer);
			dirty = true;
		}
		if (std::erase_if(ranges, [=](const ReadRange &range) { return range.peer == peer; }) || pending) {
			dirty = true;
		}
		if (ready && dirty) {
			flush();
		}
	}

	void flush() {
		if (!ready || !dirty) {
			return;
		}
		dirty = false;
		pending = true;
		const auto token = ++revision;
		auto prepare = Vault::PrepareWrite(local, kReadFile);
		crl::async([weak = base::make_weak(this), token, entries = ranges,
				prepare = std::move(prepare)] {
			auto publish = prepare(SerializeReads(entries));
			crl::on_main([weak, token, publish = std::move(publish)] {
				if (const auto strong = weak.get(); strong && strong->revision == token) {
					publish();
					strong->pending = false;
				}
			});
		});
	}

	void save() {
		if (dirty || pending) {
			if (!ready) {
				merge(DeserializeReads(Vault::Read(local, kReadFile)));
			}
			Vault::Write(local, kReadFile, SerializeReads(ranges));
		}
	}

	const Storage::Account &local;
	ReadRanges ranges;
	std::set<PeerId> cleared;
	base::Timer timer;
	uint64 revision = 0;
	bool ready = false;
	bool dirty = false;
	bool pending = false;
	rpl::lifetime lifetime;
};

TimeId ObservedReadTime(not_null<HistoryItem*> item) {
	if (!Config::ObserveReadTimes.current() || !item->out() || !IsServerMsgId(item->id)) {
		return 0;
	}
	const auto history = item->history();
	const auto user = history->peer->asUser();
	if (history->peer->isBroadcast() || (user && user->isBot())) {
		return 0;
	}
	const auto &entries = Vault::ForSession<ReadStore>(&history->session()).ranges;
	for (auto i = entries.rbegin(); i != entries.rend(); ++i) {
		if (i->peer == history->peer->id && item->id > i->from && item->id <= i->to) {
			return i->time;
		}
	}
	return 0;
}

[[nodiscard]] QString Line(const QString &label, const QString &value) {
	return label + u": "_q + value;
}

[[nodiscard]] QString Date(TimeId date) {
	return langDateTimeFull(base::unixtime::parse(date));
}

[[nodiscard]] QString PeerLine(
		const QString &label,
		not_null<PeerData*> peer) {
	return Line(
		label,
		u"%1 (%2)"_q.arg(
			peer->name(),
			QString::number(peer->id.value & PeerId::kChatTypeMask)));
}

[[nodiscard]] QString Resolution(int width, int height) {
	return Line(
		tr::lng_entiny_details_resolution(tr::now),
		u"%1x%2"_q.arg(width).arg(height));
}

[[nodiscard]] QStringList Collect(not_null<HistoryItem*> item) {
	auto result = QStringList();
	result.push_back(Line(
		tr::lng_entiny_details_message_id(tr::now),
		QString::number(item->id.bare)));
	result.push_back(Line(
		tr::lng_entiny_details_chat_id(tr::now),
		QString::number(
			item->history()->peer->id.value & PeerId::kChatTypeMask)));
	result.push_back(PeerLine(
		tr::lng_entiny_details_sender(tr::now),
		item->from()));
	result.push_back(Line(
		tr::lng_entiny_details_date(tr::now),
		Date(item->date())));
	if (const auto read = ObservedReadTime(item)) {
		result.push_back(Line(tr::lng_entiny_observed_read_at(tr::now), Date(read)));
	}
	if (const auto edited = item->Get<HistoryMessageEdited>()) {
		if (edited->date) {
			result.push_back(Line(
				tr::lng_entiny_details_edited(tr::now),
				Date(edited->date)));
		}
	}
	if (const auto forwarded = item->Get<HistoryMessageForwarded>()) {
		const auto from = tr::lng_entiny_details_forwarded_from(tr::now);
		if (const auto sender = forwarded->originalSender) {
			result.push_back(PeerLine(from, sender));
		} else if (const auto &hidden = forwarded->originalHiddenSenderInfo) {
			result.push_back(Line(from, hidden->name));
		}
		if (forwarded->originalDate) {
			result.push_back(Line(
				tr::lng_entiny_details_forwarded_date(tr::now),
				Date(forwarded->originalDate)));
		}
	}
	if (const auto views = item->viewsCount(); views > 0) {
		result.push_back(Line(
			tr::lng_entiny_details_views(tr::now),
			QString::number(views)));
	}
	if (const auto group = item->groupId()) {
		result.push_back(Line(
			tr::lng_entiny_details_album(tr::now),
			QString::number(group.value)));
	}
	const auto media = item->media();
	if (const auto document = media ? media->document() : nullptr) {
		if (const auto name = document->filename(); !name.isEmpty()) {
			result.push_back(Line(
				tr::lng_entiny_details_file_name(tr::now),
				name));
		}
		result.push_back(Line(
			tr::lng_entiny_details_file_type(tr::now),
			document->mimeString()));
		result.push_back(Line(
			tr::lng_entiny_details_file_size(tr::now),
			::Ui::FormatSizeText(document->size)));
		if (!document->dimensions.isEmpty()) {
			result.push_back(Resolution(
				document->dimensions.width(),
				document->dimensions.height()));
		}
		result.push_back(Line(
			tr::lng_entiny_details_media_id(tr::now),
			QString::number(document->id)));
	} else if (const auto photo = media ? media->photo() : nullptr) {
		result.push_back(Resolution(photo->width(), photo->height()));
		result.push_back(Line(
			tr::lng_entiny_details_media_id(tr::now),
			QString::number(photo->id)));
	}
	return result;
}

[[nodiscard]] QJsonObject CollectJson(not_null<HistoryItem*> item) {
	const auto peer = item->history()->peer;
	const auto sender = item->from();
	auto result = QJsonObject{
		{ u"message_id"_q, QString::number(item->id.bare) },
		{ u"peer_id"_q, QString::number(peer->id.value & PeerId::kChatTypeMask) },
		{ u"sender_id"_q, QString::number(sender->id.value & PeerId::kChatTypeMask) },
		{ u"date"_q, qint64(item->date()) },
	};
	if (!Restrictions::ForbidsCopy(item)) {
		result.insert(u"text"_q, item->originalText().text);
	}
	if (const auto edited = item->Get<HistoryMessageEdited>(); edited && edited->date) {
		result.insert(u"edited"_q, qint64(edited->date));
	}
	if (const auto group = item->groupId()) {
		result.insert(u"album_id"_q, QString::number(group.value));
	}
	const auto media = item->media();
	if (const auto document = media ? media->document() : nullptr) {
		result.insert(u"document_id"_q, QString::number(document->id));
		result.insert(u"file_name"_q, document->filename());
		result.insert(u"mime_type"_q, document->mimeString());
	} else if (const auto photo = media ? media->photo() : nullptr) {
		result.insert(u"photo_id"_q, QString::number(photo->id));
	}
	return result;
}

[[nodiscard]] bool CanShowInsights(not_null<HistoryItem*> item) {
	if (Config::StreamerMode.current()
		|| !item->isRegular()
		|| item->isService()
		|| item->isEmpty()
		|| item->isSponsored()
		|| item->isEphemeral()
		|| item->isFakeHistoryItem()
		|| item->entinyDeleted
		|| item->displayHiddenSenderInfo()
		|| item->ttlDestroyAt()
		|| item->paidType() != PaidPostType::None
		|| item->starsPaid()
		|| Restrictions::IsCopyRestricted(item)
		|| LocalHide::IsHidden(item)
		|| LocalHide::IsBlockedInGroup(item)
		|| item->Get<HistoryMessageRestrictions>()
		|| item->isMediaSensitive()
		|| item->hasPossibleRestrictions()) {
		return false;
	}
	if (const auto media = item->media()) {
		if (media->invoice() || media->ttlSeconds() || media->hasSpoiler()) {
			return false;
		}
	}
	for (const auto &entity : item->originalText().entities) {
		if (entity.type() == EntityType::Spoiler) {
			return false;
		}
	}
	return true;
}

void AppendInsights(
		not_null<HistoryItem*> item,
		QStringList &text,
		QJsonObject &json) {
	const auto addCount = [&](const QString &label, const QString &key, int count) {
		text.push_back(Line(label, QString::number(count)));
		json.insert(key, count);
	};
	const auto addFlag = [&](const QString &label, const QString &key) {
		text.push_back(Line(label, tr::lng_box_yes(tr::now)));
		json.insert(key, true);
	};
	if (const auto replies = item->repliesCount(); replies > 0) {
		addCount(
			item->repliesAreComments()
				? tr::lng_comments_header_none(tr::now)
				: tr::lng_replies_messages(tr::now),
			u"replies"_q,
			replies);
	}
	if (const auto views = item->Get<HistoryMessageViews>()
		; views && views->forwardsCount > 0) {
		addCount(
			tr::lng_entiny_details_forwards(tr::now),
			u"forwards"_q,
			views->forwardsCount);
	}
	if (const auto boosts = item->boostsApplied(); boosts > 0) {
		addCount(
			tr::lng_entiny_details_boosts(tr::now),
			u"from_boosts_applied"_q,
			boosts);
	}
	if (item->media() && item->invertMedia()) {
		addFlag(tr::lng_entiny_details_invert_media(tr::now), u"invert_media"_q);
	}
	if (item->media() && item->awaitingVideoProcessing()) {
		addFlag(
			tr::lng_entiny_details_video_processing(tr::now),
			u"video_processing_pending"_q);
	}
}

void DetailsBox(
		not_null<::Ui::GenericBox*> box,
		not_null<::Window::SessionController*> controller,
		QString text,
		QString json) {
	box->setTitle(json.isEmpty()
		? tr::lng_entiny_message_json()
		: tr::lng_entiny_message_details());
	if (!json.isEmpty()) {
		box->addButton(tr::lng_entiny_message_json(), [=] {
			controller->show(Box(DetailsBox, controller, json, QString()));
		});
	}
	box->setWidth(st::boxWideWidth);
	const auto label = box->addRow(object_ptr<::Ui::FlatLabel>(
		box,
		text,
		st::boxLabel));
	label->setBreakEverywhere(true);
	label->setSelectable(true);
	box->addButton(tr::lng_close(), [=] {
		box->closeBox();
	});
	box->addLeftButton(tr::lng_group_invite_context_copy(), [=] {
		QGuiApplication::clipboard()->setText(text);
	});
}

} // namespace

void WatchObservedReads(not_null<Main::Session*> session) {
	(void)Vault::ForSession<ReadStore>(session);
}

void ForgetObservedReads(not_null<const History*> history) {
	if (Config::ObserveReadTimes.current()) {
		Vault::ForSession<ReadStore>(&history->session()).forget(history->peer->id);
	}
}

void RecordObservedRead(not_null<History*> history, MsgId until) {
	const auto user = history->peer->asUser();
	if (!Config::ObserveReadTimes.current() || history->peer->isSelf()
		|| history->peer->isBroadcast() || (user && user->isBot())) {
		return;
	}
	const auto from = history->outboxReadTillId();
	if (!IsServerMsgId(until) || until <= from) {
		return;
	}
	Vault::ForSession<ReadStore>(&history->session()).add({
		history->peer->id,
		IsServerMsgId(from) ? from : until - 1,
		until,
		base::unixtime::now(),
	});
}

void Show(
		not_null<::Window::SessionController*> controller,
		not_null<HistoryItem*> item) {
	auto text = Collect(item);
	auto json = CollectJson(item);
	if (Config::MessageInsights.current()
		&& (&item->history()->session() == &controller->session())
		&& CanShowInsights(item)) {
		AppendInsights(item, text, json);
	}
	controller->show(Box(
		DetailsBox,
		controller,
		text.join(QChar('\n')),
		QString::fromUtf8(QJsonDocument(json).toJson())));
}

void AddAction(
		not_null<::Ui::PopupMenu*> menu,
		not_null<::Window::SessionController*> controller,
		HistoryItem *item) {
	if (!Config::MessageDetails.current()
		|| !item
		|| !item->isRegular()
		|| (&item->history()->session() != &controller->session())) {
		return;
	}
	const auto itemId = item->fullId();
	menu->addAction(tr::lng_entiny_message_details(tr::now), [=] {
		if (const auto item = controller->session().data().message(itemId)) {
			Show(controller, item);
		}
	}, &st::menuIconInfo);
}

} // namespace Entiny::MessageDetails

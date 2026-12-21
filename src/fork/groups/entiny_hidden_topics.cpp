#include "entiny/groups/entiny_hidden_topics.h"

#include "base/flat_map.h"
#include "base/flat_set.h"
#include "data/data_forum.h"
#include "data/data_forum_topic.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault_file.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"

#include <QtCore/QDataStream>

namespace Entiny::HiddenTopics {
namespace {

constexpr auto kVersion = quint32(1);
constexpr auto kMaxForums = quint32(4096);
constexpr auto kMaxTopicsPerForum = quint32(4096);

struct Store {
	explicit Store(not_null<Main::Session*> session)
	: file(session, u"hidden_topics"_q, [this](QDataStream &stream) {
		stream << kVersion << quint32(forums.size());
		for (const auto &[peerId, topicIds] : forums) {
			stream << SerializePeerId(peerId) << quint32(topicIds.size());
			for (const auto rootId : topicIds) {
				stream << qint64(rootId.bare);
			}
		}
	}) {
		auto stream = QDataStream(file.read());
		stream.setVersion(QDataStream::Qt_5_1);
		auto version = quint32();
		auto forumCount = quint32();
		stream >> version >> forumCount;
		if (version != kVersion || forumCount > kMaxForums) {
			return;
		}
		for (auto i = quint32(); i != forumCount; ++i) {
			auto rawPeer = quint64();
			auto topicCount = quint32();
			stream >> rawPeer >> topicCount;
			if (stream.status() != QDataStream::Ok
				|| topicCount > kMaxTopicsPerForum) {
				break;
			}
			const auto peerId = DeserializePeerId(rawPeer);
			auto set = base::flat_set<MsgId>();
			for (auto j = quint32(); j != topicCount; ++j) {
				auto rawTopic = qint64();
				stream >> rawTopic;
				if (stream.status() != QDataStream::Ok) {
					break;
				}
				if (const auto id = MsgId(rawTopic); IsServerMsgId(id)) {
					set.emplace(id);
				}
			}
			if (peerId && !set.empty()) {
				forums.emplace(peerId, std::move(set));
			}
		}
	}

	void changed() {
		file.changed();
		file.save();
		updates.fire({});
	}

	void save() {
		file.save();
	}

	base::flat_map<PeerId, base::flat_set<MsgId>> forums;
	base::flat_map<PeerId, base::flat_set<MsgId>> pinned;
	Vault::File file;
	rpl::event_stream<> updates;
};

[[nodiscard]] bool SupportedForum(PeerData *peer) {
	return peer && peer->isForum() && !peer->isBot();
}

void RestoreTopicVisibility(
		Store &store,
		not_null<Data::Forum*> forum,
		MsgId rootId) {
	const auto peerId = forum->peer()->id;
	auto wasPinned = false;
	if (const auto p = store.pinned.find(peerId); p != end(store.pinned)) {
		wasPinned = p->second.remove(rootId);
		if (p->second.empty()) {
			store.pinned.erase(p);
		}
	}
	if (const auto topic = forum->topicFor(rootId)) {
		topic->updateChatListSortPosition();
		topic->updateChatListExistence();
		if (wasPinned) {
			forum->owner().setPinnedFromEntryList(topic, true);
		}
	} else {
		forum->requestTopic(rootId);
	}
}

} // namespace

bool IsHidden(not_null<const Data::ForumTopic*> topic) {
	if (!Config::HiddenForumTopics.current()
		|| !SupportedForum(topic->peer())) {
		return false;
	}
	const auto &store = Vault::ForSession<Store>(&topic->session());
	const auto i = store.forums.find(topic->peer()->id);
	return (i != end(store.forums)) && i->second.contains(topic->rootId());
}

bool HasHidden(not_null<Data::Forum*> forum) {
	if (!Config::HiddenForumTopics.current()
		|| !SupportedForum(forum->peer())) {
		return false;
	}
	const auto &store = Vault::ForSession<Store>(&forum->session());
	const auto i = store.forums.find(forum->peer()->id);
	return (i != end(store.forums)) && !i->second.empty();
}

void RecordPinned(not_null<Data::ForumTopic*> topic, bool pinned) {
	if (!SupportedForum(topic->peer())) {
		return;
	}
	auto &store = Vault::ForSession<Store>(&topic->session());
	const auto peerId = topic->peer()->id;
	if (pinned) {
		store.pinned[peerId].emplace(topic->rootId());
	} else if (const auto i = store.pinned.find(peerId);
			i != end(store.pinned)) {
		i->second.remove(topic->rootId());
		if (i->second.empty()) {
			store.pinned.erase(i);
		}
	}
}

void IncludeHiddenPins(
		not_null<Data::Forum*> forum,
		QVector<MTPint> &topics) {
	if (!Config::HiddenForumTopics.current()
		|| !SupportedForum(forum->peer())) {
		return;
	}
	const auto &store = Vault::ForSession<Store>(&forum->session());
	const auto peerId = forum->peer()->id;
	const auto p = store.pinned.find(peerId);
	const auto h = store.forums.find(peerId);
	if (p == end(store.pinned) || h == end(store.forums)) {
		return;
	}
	for (const auto rootId : p->second) {
		if (!h->second.contains(rootId)) {
			continue;
		}
		const auto mtpId = MTP_int(rootId.bare);
		if (!topics.contains(mtpId)) {
			topics.push_back(mtpId);
		}
	}
}

void ApplyToggle(not_null<Main::Session*> session) {
	auto &store = Vault::ForSession<Store>(session);
	const auto enabled = Config::HiddenForumTopics.current();
	for (const auto &[peerId, topicIds] : store.forums) {
		const auto peer = session->data().peerLoaded(peerId);
		const auto forum = peer ? peer->forum() : nullptr;
		if (!forum || !SupportedForum(peer)) {
			continue;
		}
		for (const auto rootId : topicIds) {
			if (enabled) {
				if (const auto topic = forum->topicFor(rootId)) {
					if (topic->isPinnedDialog(FilterId())) {
						store.pinned[peerId].emplace(rootId);
					}
					topic->updateChatListExistence();
				}
			} else {
				RestoreTopicVisibility(store, forum, rootId);
			}
		}
		forum->entinyReorderLastTopics();
	}
}

void Hide(
		not_null<Window::SessionController*> controller,
		not_null<Data::ForumTopic*> topic) {
	if (!Config::HiddenForumTopics.current()
		|| !SupportedForum(topic->peer())
		|| !IsServerMsgId(topic->rootId())) {
		return;
	}
	const auto forum = topic->forum();
	const auto peer = forum->peer();
	auto &store = Vault::ForSession<Store>(&forum->session());
	if (topic->isPinnedDialog(FilterId())) {
		store.pinned[peer->id].emplace(topic->rootId());
	}
	if (!store.forums[peer->id].emplace(topic->rootId()).second) {
		return;
	}
	store.changed();
	if (controller->activeChatCurrent().topic() == topic) {
		if (peer->useSubsectionTabs()) {
			controller->showPeerHistory(peer);
		} else {
			controller->showForum(forum);
		}
	}
	topic->updateChatListExistence();
	forum->entinyReorderLastTopics();
}

void Restore(not_null<Data::Forum*> forum, MsgId rootId) {
	if (!SupportedForum(forum->peer())) {
		return;
	}
	auto &store = Vault::ForSession<Store>(&forum->session());
	const auto i = store.forums.find(forum->peer()->id);
	if (i == end(store.forums) || !i->second.remove(rootId)) {
		return;
	}
	if (i->second.empty()) {
		store.forums.erase(i);
	}
	store.changed();
	RestoreTopicVisibility(store, forum, rootId);
	forum->entinyReorderLastTopics();
}

void RestoreAll(not_null<Data::Forum*> forum) {
	if (!SupportedForum(forum->peer())) {
		return;
	}
	auto &store = Vault::ForSession<Store>(&forum->session());
	const auto i = store.forums.find(forum->peer()->id);
	if (i == end(store.forums)) {
		return;
	}
	const auto restored = std::vector<MsgId>(i->second.begin(), i->second.end());
	store.forums.erase(i);
	store.changed();
	for (const auto rootId : restored) {
		RestoreTopicVisibility(store, forum, rootId);
	}
	forum->entinyReorderLastTopics();
}

void ShowBox(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller,
		not_null<Data::Forum*> forum) {
	const auto session = &forum->session();
	const auto weak = base::make_weak(forum);
	auto &store = Vault::ForSession<Store>(session);
	box->setTitle(tr::lng_entiny_hidden_forum_topics());
	box->setWidth(st::boxWideWidth);
	const auto rows = box->addRow(object_ptr<Ui::VerticalLayout>(box));

	const auto update = [=, &store] {
		rows->clear();
		const auto strong = weak.get();
		if (!strong) {
			box->closeBox();
			return;
		}
		const auto i = store.forums.find(strong->peer()->id);
		if (i == end(store.forums) || i->second.empty()) {
			box->closeBox();
			return;
		}
		for (const auto rootId : i->second) {
			const auto topic = strong->topicFor(rootId);
			const auto title = (topic && !topic->title().isEmpty())
				? topic->title()
				: tr::lng_entiny_forum_topic_number(
					tr::now,
					lt_number,
					QString::number(rootId.bare));
			const auto button = rows->add(
				object_ptr<Ui::LinkButton>(rows, title));
			button->setClickedCallback([=] {
				crl::on_main(box, [=] {
					if (const auto strong = weak.get()) {
						Restore(strong, rootId);
					}
				});
			});
		}
	};

	store.updates.events() | rpl::on_next(update, box->lifetime());
	box->addLeftButton(tr::lng_entiny_show_all_hidden_forum_topics(), [=] {
		if (const auto strong = weak.get()) {
			RestoreAll(strong);
		}
		box->closeBox();
	});
	box->addButton(tr::lng_close(), [=] { box->closeBox(); });
	update();
}

void AddContextActions(
		not_null<Window::SessionController*> controller,
		PeerData *peer,
		Data::ForumTopic *topic,
		bool fromSubsectionTabs,
		const Window::PeerMenuCallback &add) {
	if (!Config::HiddenForumTopics.current() || !SupportedForum(peer)) {
		return;
	}
	const auto forum = peer->forum();
	if (!forum) {
		return;
	}
	if (topic) {
		const auto rootId = topic->rootId();
		add(
			tr::lng_entiny_hide_forum_topic_locally(tr::now),
			[=] {
				if (const auto f = peer->forum()) {
					if (const auto t = f->topicFor(rootId)) {
						Hide(controller, t);
					}
				}
			},
			&st::menuIconArchive);
	}
	if ((topic || fromSubsectionTabs) && HasHidden(forum)) {
		add(
			tr::lng_entiny_hidden_forum_topics(tr::now),
			[=] {
				if (const auto f = peer->forum()) {
					controller->show(Box(ShowBox, controller, f));
				}
			},
			&st::menuIconUnarchive);
	}
}

void AddForumMenuAction(
		not_null<Window::SessionController*> controller,
		PeerData *peer,
		const Window::PeerMenuCallback &add) {
	if (!Config::HiddenForumTopics.current() || !SupportedForum(peer)) {
		return;
	}
	const auto forum = peer->forum();
	if (!forum || !HasHidden(forum)) {
		return;
	}
	add(
		tr::lng_entiny_hidden_forum_topics(tr::now),
		[=] {
			if (const auto f = peer->forum()) {
				controller->show(Box(ShowBox, controller, f));
			}
		},
		&st::menuIconUnarchive);
}

} // namespace Entiny::HiddenTopics

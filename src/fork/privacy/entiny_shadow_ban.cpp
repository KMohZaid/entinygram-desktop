#include "entiny/privacy/entiny_shadow_ban.h"

#include "base/flat_set.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_thread.h"
#include "data/data_user.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/widgets/popup_menu.h"
#include "window/window_session_controller.h"
#include "styles/style_menu_icons.h"

#include <rpl/rpl.h>

#include <QtCore/QDataStream>

namespace Entiny::ShadowBan {
namespace {

constexpr auto kVersion = quint32(1);
constexpr auto kMaxEntries = quint32(10000);

rpl::event_stream<not_null<Main::Session*>> Updates;

struct Store {
	explicit Store(not_null<Main::Session*> session)
	: file(session, u"shadow_ban"_q, [this](QDataStream &stream) {
		stream << kVersion << quint32(ids.size());
		for (const auto id : ids) {
			stream << SerializePeerId(id);
		}
	}) {
		auto stream = QDataStream(file.read());
		stream.setVersion(QDataStream::Qt_5_1);
		auto version = quint32();
		auto count = quint32();
		stream >> version >> count;
		if (version != kVersion || count > kMaxEntries) {
			return;
		}
		for (auto i = quint32(); i != count; ++i) {
			auto raw = quint64();
			stream >> raw;
			if (stream.status() != QDataStream::Ok) {
				break;
			}
			if (const auto id = DeserializePeerId(raw)) {
				ids.emplace(id);
			}
		}
	}

	void changed(not_null<Main::Session*> session) {
		file.changed();
		file.save();
		Updates.fire_copy(session);
	}

	void save() {
		file.save();
	}

	base::flat_set<PeerId> ids;
	Vault::File file;
};

[[nodiscard]] QString PeerLabel(
		not_null<Main::Session*> session,
		PeerId peerId) {
	if (const auto peer = session->data().peerLoaded(peerId)) {
		if (!peer->name().isEmpty()) {
			return peer->name();
		}
	}
	return u"ID "_q + QString::number(peerId.value);
}

void ToggleWithToast(
		not_null<Window::SessionController*> controller,
		PeerId peerId) {
	const auto session = &controller->session();
	const auto name = PeerLabel(session, peerId);
	if (IsBanned(session, peerId)) {
		if (Remove(session, peerId)) {
			controller->showToast(tr::lng_entiny_shadow_ban_removed(
				tr::now,
				lt_name,
				name));
		}
	} else if (Add(session, peerId)) {
		controller->showToast(tr::lng_entiny_shadow_ban_added(
			tr::now,
			lt_name,
			name));
	}
}

} // namespace

bool CanShadowBan(PeerData *peer) {
	return peer
		&& !peer->isSelf()
		&& (peer->isUser() || peer->isBroadcast());
}

bool IsBanned(not_null<Main::Session*> session, PeerId peerId) {
	if (!peerId) {
		return false;
	}
	const auto &store = Vault::ForSession<Store>(session);
	return !store.ids.empty() && store.ids.contains(peerId);
}

bool IsHidden(not_null<const HistoryItem*> item) {
	if (!Config::ShadowBan.current()
		|| !item->isRegular()
		|| item->isService()
		|| item->isDiscussionPost()) {
		return false;
	}
	const auto peer = item->history()->peer;
	if (!peer->isChat() && !peer->isMegagroup()) {
		return false;
	}
	const auto &store = Vault::ForSession<Store>(&item->history()->session());
	if (store.ids.empty()) {
		return false;
	}
	const auto from = item->from();
	if (from->id != peer->id && store.ids.contains(from->id)) {
		return true;
	}
	if (const auto original = item->originalSender()) {
		if (original->id != peer->id && store.ids.contains(original->id)) {
			return true;
		}
	}
	return false;
}

bool ShouldSkipNotification(const Data::ItemNotification &notification) {
	if (!Config::ShadowBan.current()) {
		return false;
	}
	const auto item = notification.item;
	if (IsHidden(item)) {
		return true;
	}
	if (const auto sender = notification.reactionOrVoteSender) {
		const auto peer = item->history()->peer;
		if ((peer->isChat() || peer->isMegagroup())
			&& sender->id != peer->id
			&& IsBanned(&item->history()->session(), sender->id)) {
			return true;
		}
	}
	return false;
}

std::vector<PeerId> List(not_null<Main::Session*> session) {
	const auto &store = Vault::ForSession<Store>(session);
	return { store.ids.begin(), store.ids.end() };
}

bool Add(not_null<Main::Session*> session, PeerId peerId) {
	if (!peerId || peerId == session->userPeerId()) {
		return false;
	}
	auto &store = Vault::ForSession<Store>(session);
	if (!store.ids.emplace(peerId).second) {
		return false;
	}
	store.changed(session);
	return true;
}

bool Remove(not_null<Main::Session*> session, PeerId peerId) {
	auto &store = Vault::ForSession<Store>(session);
	if (!store.ids.remove(peerId)) {
		return false;
	}
	store.changed(session);
	return true;
}

void Clear(not_null<Main::Session*> session) {
	auto &store = Vault::ForSession<Store>(session);
	if (store.ids.empty()) {
		return;
	}
	store.ids.clear();
	store.changed(session);
}

rpl::producer<> Changes(not_null<Main::Session*> session) {
	// entiny: Data::Session subscribes before Main::Session::_lifetime is constructed.
	return Updates.events(
	) | rpl::filter([=](not_null<Main::Session*> target) {
		return target == session;
	}) | rpl::to_empty;
}

void AddMessageAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		HistoryItem *item) {
	if (!Config::ShadowBan.current()
		|| !item
		|| !item->isRegular()
		|| item->isService()
		|| (&item->history()->session() != &controller->session())) {
		return;
	}
	const auto peer = item->history()->peer;
	if (!peer->isChat() && !peer->isMegagroup()) {
		return;
	}
	const auto sender = item->from();
	if (sender->id == peer->id || !CanShadowBan(sender)) {
		return;
	}
	const auto senderId = sender->id;
	const auto banned = IsBanned(&controller->session(), senderId);
	menu->addAction(
		(banned
			? tr::lng_entiny_shadow_ban_unban
			: tr::lng_entiny_shadow_ban_action)(tr::now),
		[=] { ToggleWithToast(controller, senderId); },
		banned ? &st::menuIconUnblock : &st::menuIconBlock);
}

void AddProfileAction(
		not_null<Window::SessionController*> controller,
		PeerData *peer,
		const Window::PeerMenuCallback &add) {
	if (!Config::ShadowBan.current() || !CanShadowBan(peer)) {
		return;
	}
	const auto peerId = peer->id;
	const auto banned = IsBanned(&controller->session(), peerId);
	add(
		(banned
			? tr::lng_entiny_shadow_ban_unban
			: tr::lng_entiny_shadow_ban_action)(tr::now),
		[=] { ToggleWithToast(controller, peerId); },
		banned ? &st::menuIconUnblock : &st::menuIconBlock);
}

} // namespace Entiny::ShadowBan

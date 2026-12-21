#pragma once

#include "base/basic_types.h"
#include "data/data_peer_id.h"
#include "window/window_peer_menu.h"

#include <rpl/producer.h>

#include <vector>

class HistoryItem;
class PeerData;

namespace Data {
struct ItemNotification;
} // namespace Data

namespace Main {
class Session;
} // namespace Main

namespace Ui {
class PopupMenu;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Entiny::ShadowBan {

[[nodiscard]] bool CanShadowBan(PeerData *peer);
[[nodiscard]] bool IsBanned(not_null<Main::Session*> session, PeerId peerId);
[[nodiscard]] bool IsHidden(not_null<const HistoryItem*> item);
[[nodiscard]] bool ShouldSkipNotification(
	const Data::ItemNotification &notification);

[[nodiscard]] std::vector<PeerId> List(not_null<Main::Session*> session);
bool Add(not_null<Main::Session*> session, PeerId peerId);
bool Remove(not_null<Main::Session*> session, PeerId peerId);
void Clear(not_null<Main::Session*> session);

[[nodiscard]] rpl::producer<> Changes(not_null<Main::Session*> session);

void AddMessageAction(
	not_null<Ui::PopupMenu*> menu,
	not_null<Window::SessionController*> controller,
	HistoryItem *item);

void AddProfileAction(
	not_null<Window::SessionController*> controller,
	PeerData *peer,
	const Window::PeerMenuCallback &add);

} // namespace Entiny::ShadowBan

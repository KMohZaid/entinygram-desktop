#pragma once

#include "base/basic_types.h"
#include "window/window_peer_menu.h"

class PeerData;

namespace Data {
class Forum;
class ForumTopic;
} // namespace Data

namespace Main {
class Session;
} // namespace Main

namespace Ui {
class GenericBox;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Entiny::HiddenTopics {

[[nodiscard]] bool IsHidden(not_null<const Data::ForumTopic*> topic);
[[nodiscard]] bool HasHidden(not_null<Data::Forum*> forum);

void RecordPinned(not_null<Data::ForumTopic*> topic, bool pinned);
void IncludeHiddenPins(
	not_null<Data::Forum*> forum,
	QVector<MTPint> &topics);

void ApplyToggle(not_null<Main::Session*> session);

void Hide(
	not_null<Window::SessionController*> controller,
	not_null<Data::ForumTopic*> topic);
void Restore(not_null<Data::Forum*> forum, MsgId rootId);
void RestoreAll(not_null<Data::Forum*> forum);

void ShowBox(
	not_null<Ui::GenericBox*> box,
	not_null<Window::SessionController*> controller,
	not_null<Data::Forum*> forum);

void AddContextActions(
	not_null<Window::SessionController*> controller,
	PeerData *peer,
	Data::ForumTopic *topic,
	bool fromSubsectionTabs,
	const Window::PeerMenuCallback &add);

void AddForumMenuAction(
	not_null<Window::SessionController*> controller,
	PeerData *peer,
	const Window::PeerMenuCallback &add);

} // namespace Entiny::HiddenTopics

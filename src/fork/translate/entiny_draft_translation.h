#pragma once

#include "base/basic_types.h"
#include "ui/text/text_entity.h"

class PeerData;

namespace Ui {
class InputField;
class PopupMenu;
}

namespace Window {
class SessionController;
}

namespace Entiny::DraftTranslation {

void ChooseLanguage(not_null<Window::SessionController*> controller);
void AddChatLanguageAction(
	not_null<Ui::PopupMenu*> menu,
	not_null<Window::SessionController*> controller,
	Fn<PeerData*()> peer);
void AddInputAction(
	not_null<Window::SessionController*> controller,
	not_null<Ui::InputField*> field,
	Fn<PeerData*()> peer,
	bool caption = false);
[[nodiscard]] bool InterceptSend(
	not_null<Window::SessionController*> controller,
	not_null<PeerData*> peer,
	const TextWithTags &text,
	Fn<void(TextWithTags)> send,
	bool caption = false);

}

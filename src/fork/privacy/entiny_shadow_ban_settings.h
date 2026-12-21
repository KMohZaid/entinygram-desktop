#pragma once

#include "base/basic_types.h"

namespace Settings::Builder {
class SectionBuilder;
} // namespace Settings::Builder

namespace Ui {
class GenericBox;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Entiny::ShadowBan {

void AddListButton(Settings::Builder::SectionBuilder &builder);

void ShowListBox(
	not_null<Ui::GenericBox*> box,
	not_null<Window::SessionController*> controller);

} // namespace Entiny::ShadowBan

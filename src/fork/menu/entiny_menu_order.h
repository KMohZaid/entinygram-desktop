#pragma once

#include "base/basic_types.h"
#include <QtCore/QStringList>

#include <rpl/producer.h>

#include <QtWidgets/QWidget>

namespace Ui {
class GenericBox;
class VerticalLayout;
} // namespace Ui

namespace Main {
class Session;
} // namespace Main

namespace Entiny::MenuOrder {

enum class Menu {
	Main,
	Settings,
	Profile,
	ChatActions,
};

inline constexpr auto kProperty = "entinyMenuKey";

[[nodiscard]] bool Shown(Menu menu, const QString &key);
[[nodiscard]] QStringList ChatActionKeys();
[[nodiscard]] rpl::producer<bool> RowShown(
	Menu menu,
	const QString &key,
	rpl::producer<bool> shown = nullptr);

template <typename Widget>
Widget *Mark(Widget *widget, const QString &key) {
	if (widget && !key.isEmpty()) {
		static_cast<QWidget*>(widget)->setProperty(kProperty, key);
	}
	return widget;
}

template <typename Widget>
not_null<Widget*> Mark(not_null<Widget*> widget, const QString &key) {
	Mark(widget.get(), key);
	return widget;
}

void Apply(not_null<::Ui::VerticalLayout*> container, Menu menu);

void OrderBox(not_null<::Ui::GenericBox*> box, Menu menu);
void ProfileOrderBox(
	not_null<::Ui::GenericBox*> box,
	not_null<::Main::Session*> session);
[[nodiscard]] bool OwnProfileRowShown(
	not_null<::Main::Session*> session,
	const QString &key);
void ApplyOwnProfileOrder(
	not_null<::Ui::VerticalLayout*> container,
	not_null<::Main::Session*> session);

} // namespace Entiny::MenuOrder

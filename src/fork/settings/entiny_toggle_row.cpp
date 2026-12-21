#include "entiny/settings/entiny_toggle_row.h"

#include "base/options.h"
#include "entiny/config/entiny_config.h"
#include "entiny/settings/entiny_row_descriptions.h"
#include "lang/lang_keys.h"
#include "settings/detailed_settings_button.h"
#include "settings/settings_builder.h"
#include "ui/painter.h"
#include "ui/vertical_list.h"
#include "ui/widgets/checkbox.h"
#include "ui/wrap/vertical_layout.h"
#include "ui/rp_widget.h"
#include "ui/widgets/buttons.h"
#include "styles/palette.h"
#include "styles/style_basic.h"
#include "styles/style_entiny_settings.h"
#include "styles/style_settings.h"

#include <algorithm>

namespace Settings {
namespace {

[[nodiscard]] const style::DetailedSettingsButtonStyle &RowStyle(
		bool icon,
		bool nav) {
	return nav
		? st::entinyDetailedRowNav
		: icon
		? st::entinyDetailedRowIcon
		: st::entinyDetailedRow;
}

void AddRowBadge(
		not_null<DetailedSettingsButton*> button,
		const style::DetailedSettingsButtonStyle &st,
		rpl::producer<QString> title,
		rpl::producer<QString> badge,
		std::shared_ptr<rpl::variable<bool>> expanded = nullptr) {
	const auto widget = Ui::CreateChild<Ui::AbstractButton>(button.get());
	if (!expanded) {
		widget->setAttribute(Qt::WA_TransparentForMouseEvents);
	}
	struct State {
		QString badge;
		int badgeWidth = 0;
	};
	const auto state = widget->lifetime().make_state<State>();
	const auto arrow = &st::settingsPremiumArrow;
	const auto relayout = [=, &st](const QString &name) {
		const auto &font = st::semiboldFont;
		const auto &padding = st::entinyRowBadgePadding;
		state->badgeWidth = state->badge.isEmpty()
			? 0
			: (padding.left() + font->width(state->badge) + padding.right());
		const auto chevron = expanded
			? (st::entinyRowBadgeGap + arrow->width())
			: 0;
		const auto width = state->badgeWidth + chevron
			+ (expanded ? st::entinyRowBadgeGap : 0);
		widget->resize(std::max(width, 1), st.button.height);
		widget->move(
			st.button.padding.left()
				+ st.button.style.font->width(name)
				+ st::entinyRowBadgeGap,
			st.button.padding.top());
		widget->setVisible(width > 0);
		widget->update();
	};
	const auto name = widget->lifetime().make_state<QString>();
	rpl::combine(
		std::move(title),
		std::move(badge)
	) | rpl::on_next([=](const QString &text, const QString &value) {
		*name = text;
		state->badge = value;
		relayout(*name);
	}, widget->lifetime());
	if (expanded) {
		widget->setPointerCursor(true);
		widget->setClickedCallback([=] {
			*expanded = !expanded->current();
		});
		expanded->value() | rpl::on_next([=](bool) {
			widget->update();
		}, widget->lifetime());
		relayout(*name);
	}
	widget->paintRequest() | rpl::on_next([=] {
		auto p = QPainter(widget);
		const auto &font = st::semiboldFont;
		const auto &padding = st::entinyRowBadgePadding;
		if (state->badgeWidth) {
			const auto height = padding.top()
				+ font->height
				+ padding.bottom();
			const auto rect = QRect(
				0,
				(widget->height() - height) / 2,
				state->badgeWidth,
				height);
			p.setPen(Qt::NoPen);
			p.setBrush(st::windowBgOver);
			{
				auto hq = PainterHighQualityEnabler(p);
				p.drawRoundedRect(rect, height / 2., height / 2.);
			}
			p.setFont(font);
			p.setPen(st::windowSubTextFg);
			p.drawText(
				rect.left() + padding.left(),
				rect.top() + padding.top() + font->ascent,
				state->badge);
		}
		if (expanded) {
			const auto x = state->badgeWidth + st::entinyRowBadgeGap;
			p.translate(
				x + arrow->width() / 2.,
				widget->height() / 2.);
			p.rotate(expanded->current() ? -90. : 90.);
			arrow->paint(
				p,
				-arrow->width() / 2,
				-arrow->height() / 2,
				widget->width());
		}
	}, widget->lifetime());
}

void AddRowChevron(not_null<DetailedSettingsButton*> button) {
	const auto arrow = Ui::CreateChild<Ui::RpWidget>(button.get());
	arrow->setAttribute(Qt::WA_TransparentForMouseEvents);
	const auto icon = &st::settingsPremiumArrow;
	arrow->resize(icon->size());
	arrow->paintRequest() | rpl::on_next([=] {
		auto painter = QPainter(arrow);
		icon->paint(painter, 0, 0, arrow->width());
	}, arrow->lifetime());
	button->sizeValue() | rpl::on_next([=](QSize size) {
		arrow->moveToRight(
			st::entinyRowChevronRight,
			(size.height() - arrow->height()) / 2,
			size.width());
	}, arrow->lifetime());
	arrow->show();
}

[[nodiscard]] object_ptr<Ui::RpWidget> MakeRow(
		not_null<Ui::VerticalLayout*> container,
		EntinyRowArgs &args,
		std::optional<rpl::producer<bool>> toggled,
		bool nav,
		std::shared_ptr<rpl::variable<bool>> expanded = nullptr) {
	const auto &st = RowStyle(args.icon != nullptr, nav);
	auto description = args.description
		? std::move(args.description)
		: rpl::producer<QString>(rpl::single(QString()));
	auto button = object_ptr<DetailedSettingsButton>(
		container,
		rpl::duplicate(args.title),
		std::move(description),
		IconDescriptor{ args.icon },
		std::move(toggled),
		st);
	if (args.badge || expanded) {
		auto badge = args.badge
			? std::move(args.badge)
			: rpl::producer<QString>(rpl::single(QString()));
		AddRowBadge(
			button.data(),
			st,
			rpl::duplicate(args.title),
			std::move(badge),
			std::move(expanded));
	}
	if (nav) {
		AddRowChevron(button.data());
	}
	return button;
}

void AddRow(
		Builder::SectionBuilder &builder,
		EntinyRowArgs &&args,
		Fn<void(not_null<DetailedSettingsButton*>)> setup,
		std::optional<rpl::producer<bool>> toggled,
		bool nav,
		std::shared_ptr<rpl::variable<bool>> expanded = nullptr) {
	auto id = args.id;
	auto title = rpl::duplicate(args.title);
	auto keywords = args.keywords;
	auto shown = base::take(args.shown);
	auto icon = IconDescriptor{ args.icon };
	builder.addControl({
		.factory = [&](not_null<Ui::VerticalLayout*> container) {
			auto row = MakeRow(
				container,
				args,
				std::move(toggled),
				nav,
				expanded);
			if (setup) {
				setup(static_cast<DetailedSettingsButton*>(row.data()));
			}
			return row;
		},
		.id = std::move(id),
		.title = std::move(title),
		.shown = std::move(shown),
		.keywords = std::move(keywords),
		.searchIcon = std::move(icon),
	});
}

} // namespace

void AddEntinyToggle(
		Builder::SectionBuilder &builder,
		const QString &id,
		rpl::producer<QString> title,
		::Entiny::Toggle &toggle,
		rpl::producer<bool> shown,
		bool inverted) {
	if (auto description = EntinyRowDescription(id)) {
		AddEntinyDetailedToggle(builder, {
			.id = id,
			.title = std::move(title),
			.description = std::move(description),
			.shown = std::move(shown),
		}, toggle, inverted);
		return;
	}
	const auto button = builder.addButton({
		.id = id,
		.title = std::move(title),
		.st = &st::settingsButtonNoIcon,
		.toggled = toggle.value() | rpl::map([=](bool value) {
			return value != inverted;
		}),
		.shown = std::move(shown),
	});
	if (button) {
		button->toggledChanges(
		) | rpl::filter([&toggle, inverted](bool value) {
			return (value != inverted) != toggle.current();
		}) | rpl::on_next([&toggle, inverted](bool value) {
			toggle.set(value != inverted);
		}, button->lifetime());
	}
}

void AddEntinyOption(
		Builder::SectionBuilder &builder,
		const QString &id,
		rpl::producer<QString> title,
		const char *option) {
	if (auto description = EntinyRowDescription(id)) {
		AddEntinyDetailedOption(builder, {
			.id = id,
			.title = std::move(title),
			.description = std::move(description),
		}, option);
		return;
	}
	auto &stored = base::options::lookup<bool>(option);
	const auto button = builder.addButton({
		.id = id,
		.title = std::move(title),
		.st = &st::settingsButtonNoIcon,
		.toggled = rpl::single(
			rpl::empty
		) | rpl::then(
			stored.changes()
		) | rpl::map([&stored] {
			return stored.value();
		}),
	});
	if (button) {
		button->toggledChanges(
		) | rpl::filter([&stored](bool value) {
			return value != stored.value();
		}) | rpl::on_next([&stored](bool value) {
			stored.set(value);
		}, button->lifetime());
	}
}

void AddEntinyDetailedToggle(
		Builder::SectionBuilder &builder,
		EntinyRowArgs &&args,
		::Entiny::Toggle &toggle,
		bool inverted) {
	AddRow(builder, std::move(args), [&toggle, inverted](
			not_null<DetailedSettingsButton*> button) {
		button->toggledChanges(
		) | rpl::filter([&toggle, inverted](bool value) {
			return (value != inverted) != toggle.current();
		}) | rpl::on_next([&toggle, inverted](bool value) {
			toggle.set(value != inverted);
		}, button->lifetime());
	}, std::optional<rpl::producer<bool>>(rpl::producer<bool>(
		toggle.value() | rpl::map([=](bool value) {
			return value != inverted;
		}))), false);
}

void AddEntinyDetailedOption(
		Builder::SectionBuilder &builder,
		EntinyRowArgs &&args,
		const char *option) {
	auto &stored = base::options::lookup<bool>(option);
	AddRow(builder, std::move(args), [&stored](
			not_null<DetailedSettingsButton*> button) {
		button->toggledChanges(
		) | rpl::filter([&stored](bool value) {
			return value != stored.value();
		}) | rpl::on_next([&stored](bool value) {
			stored.set(value);
		}, button->lifetime());
	}, std::optional<rpl::producer<bool>>(rpl::producer<bool>(
		rpl::single(
			rpl::empty
		) | rpl::then(
			stored.changes()
		) | rpl::map([&stored] {
			return stored.value();
		}))), false);
}

void AddEntinyNavRow(
		Builder::SectionBuilder &builder,
		EntinyRowArgs &&args,
		Fn<void()> onClick) {
	AddRow(builder, std::move(args), [onClick = std::move(onClick)](
			not_null<DetailedSettingsButton*> button) {
		button->addClickHandler(onClick);
	}, std::nullopt, true);
}

void AddEntinySectionRow(
		Builder::SectionBuilder &builder,
		EntinyRowArgs &&args,
		Type target) {
	const auto showOther = builder.showOther();
	AddEntinyNavRow(builder, std::move(args), [=] {
		if (showOther) {
			showOther(target);
		}
	});
}

void AddEntinyExpandable(
		Builder::SectionBuilder &builder,
		EntinyRowArgs &&args,
		::Entiny::Toggle &master,
		std::vector<EntinyGroupItem> items) {
	const auto expanded = std::make_shared<rpl::variable<bool>>(true);
	auto states = std::vector<rpl::producer<bool>>();
	states.reserve(items.size());
	for (const auto &item : items) {
		const auto inverted = item.inverted;
		states.push_back(item.toggle->value() | rpl::map([=](bool value) {
			return value != inverted;
		}));
	}
	args.badge = rpl::combine(
		master.value(),
		rpl::combine(std::move(states))
	) | rpl::map([](bool on, const std::vector<bool> &values) {
		return on
			? QString::number(std::count(values.begin(), values.end(), true))
			: tr::lng_settings_cloud_password_off(tr::now);
	});
	AddRow(builder, std::move(args), [&master](
			not_null<DetailedSettingsButton*> button) {
		button->toggledChanges(
		) | rpl::filter([&master](bool value) {
			return value != master.current();
		}) | rpl::on_next([&master](bool value) {
			master.set(value);
		}, button->lifetime());
	}, std::optional<rpl::producer<bool>>(rpl::producer<bool>(
		master.value())), false, expanded);
	builder.scope([&] {
		for (auto &item : items) {
			const auto toggle = item.toggle;
			const auto invert = item.inverted;
			builder.addControl({
				.factory = [&](not_null<Ui::VerticalLayout*> container) {
					auto checkbox = object_ptr<Ui::Checkbox>(
						container,
						rpl::duplicate(item.title),
						toggle->current() != invert);
					const auto raw = checkbox.data();
					raw->checkedChanges(
					) | rpl::filter([=](bool value) {
						return (value != invert) != toggle->current();
					}) | rpl::on_next([=](bool value) {
						toggle->set(value != invert);
					}, raw->lifetime());
					toggle->value() | rpl::on_next([=](bool value) {
						raw->setChecked(
							value != invert,
							Ui::Checkbox::NotifyAboutChange::DontNotify);
					}, raw->lifetime());
					return checkbox;
				},
				.id = item.id,
				.title = rpl::duplicate(item.title),
				.margin = st::entinyGroupItemMargin,
				.keywords = item.keywords,
			});
		}
	}, expanded->value());
}

} // namespace Settings

#pragma once

#include "settings/settings_common.h"

#include <rpl/producer.h>

#include <vector>

namespace Entiny {
class Toggle;
} // namespace Entiny

namespace Settings {
namespace Builder {
class SectionBuilder;
} // namespace Builder

void AddEntinyToggle(
	Builder::SectionBuilder &builder,
	const QString &id,
	rpl::producer<QString> title,
	::Entiny::Toggle &toggle,
	rpl::producer<bool> shown = nullptr,
	bool inverted = false);

void AddEntinyOption(
	Builder::SectionBuilder &builder,
	const QString &id,
	rpl::producer<QString> title,
	const char *option);

struct EntinyRowArgs {
	QString id;
	rpl::producer<QString> title;
	rpl::producer<QString> description;
	rpl::producer<QString> badge;
	const style::icon *icon = nullptr;
	rpl::producer<bool> shown;
	QStringList keywords;
};

void AddEntinyDetailedToggle(
	Builder::SectionBuilder &builder,
	EntinyRowArgs &&args,
	::Entiny::Toggle &toggle,
	bool inverted = false);

void AddEntinyDetailedOption(
	Builder::SectionBuilder &builder,
	EntinyRowArgs &&args,
	const char *option);

struct EntinyGroupItem {
	QString id;
	rpl::producer<QString> title;
	::Entiny::Toggle *toggle = nullptr;
	bool inverted = false;
	QStringList keywords;
};

void AddEntinyExpandable(
	Builder::SectionBuilder &builder,
	EntinyRowArgs &&args,
	::Entiny::Toggle &master,
	std::vector<EntinyGroupItem> items);

void AddEntinyNavRow(
	Builder::SectionBuilder &builder,
	EntinyRowArgs &&args,
	Fn<void()> onClick);

void AddEntinySectionRow(
	Builder::SectionBuilder &builder,
	EntinyRowArgs &&args,
	Type target);

} // namespace Settings

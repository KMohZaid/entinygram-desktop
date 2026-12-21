#pragma once

#include "base/basic_types.h"

#include <QtCore/QStringList>
#include <optional>

struct TextWithEntities;
struct TextWithTags;

namespace Main {
class Session;
}

namespace Ui {
class GenericBox;
}

namespace Window {
class SessionController;
}

namespace Entiny::Glossary {

struct Mask {
	QStringList replacements;
	quint64 revision = 0;
};

[[nodiscard]] bool ValidTerm(const QString &term);
[[nodiscard]] bool Valid(const QString &source);
[[nodiscard]] QString Plugin(not_null<Main::Session*> session);
[[nodiscard]] bool SetPlugin(
	not_null<Main::Session*> session,
	const QString &source);
void Edit(
	not_null<Ui::GenericBox*> box,
	not_null<Window::SessionController*> controller);

[[nodiscard]] std::optional<Mask> Protect(
	not_null<Main::Session*> session,
	TextWithTags &draft);
[[nodiscard]] bool Current(not_null<Main::Session*> session, const Mask &mask);
[[nodiscard]] bool Restore(
	const Mask &mask,
	TextWithEntities &result,
	int limit);

} // namespace Entiny::Glossary

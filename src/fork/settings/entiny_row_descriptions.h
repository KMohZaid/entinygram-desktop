#pragma once

#include <rpl/producer.h>

namespace Settings {

[[nodiscard]] rpl::producer<QString> EntinyRowDescription(const QString &id);

} // namespace Settings

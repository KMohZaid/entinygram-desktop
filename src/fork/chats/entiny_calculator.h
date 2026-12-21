#pragma once

#include <climits>

struct TextWithTags;

namespace Entiny::Chats {

// Recognized expressions skip translation even if the caption limit forces
// us to keep the original text.
bool ApplyCalculator(TextWithTags &draft, int maxLength = INT_MAX);

} // namespace Entiny::Chats

#pragma once

#include "ui/text/text_entity.h"

class History;

namespace Api {
struct MessageToSend;
}

namespace Entiny {

[[nodiscard]] bool CanMergeMessages(History *history);
[[nodiscard]] bool TryMergeMessages(
	const Api::MessageToSend &message,
	const TextWithEntities &text,
	int limit);

}

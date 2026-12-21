#pragma once

#include "base/basic_types.h"
#include "ui/text/text_entity.h"

#include <QtCore/QDate>
#include <QtCore/QString>
#include <QtCore/QTime>

class Painter;
class PhotoData;
class QRect;

namespace Ui::Text {
class CustomEmojiHelper;
}

namespace HistoryView {
enum class Context : char;
} // namespace HistoryView

namespace Entiny::Config {
enum class ChatCalendar;
} // namespace Entiny::Config

namespace Entiny::Chats {

[[nodiscard]] bool UsesChatCalendar(HistoryView::Context context);
[[nodiscard]] QString FormatChatDate(QDate date);
[[nodiscard]] QString CalendarDate(QDate date, Config::ChatCalendar mode);

[[nodiscard]] QString FormatTime(QTime time);
[[nodiscard]] QString FormatCount(int64 count);
[[nodiscard]] TextWithEntities CompactEditMark(Ui::Text::CustomEmojiHelper &helper);
void DrawMediaSize(Painter &p, const QRect &geometry, const PhotoData *photo);
[[nodiscard]] TextWithEntities WithForwardTime(
	TextWithEntities header,
	TimeId original,
	TimeId shown);
[[nodiscard]] bool SkipsLinkConfirmation();
[[nodiscard]] bool HidesGreetingSticker();
[[nodiscard]] bool DisablesLinkPreviews();

} // namespace Entiny::Chats

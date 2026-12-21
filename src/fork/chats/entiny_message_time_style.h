#pragma once

#include "data/data_message_reaction_id.h"
#include "entiny/config/entiny_config.h"
#include "history/history_item.h"
#include "history/history_item_components.h"
#include "history/view/history_view_bottom_info.h"
#include "history/view/history_view_element.h"
#include "ui/style/style_core_scale.h"
#include "styles/style_widgets.h"
#include "styles/style_chat.h"

#include <algorithm>

namespace Entiny::Chats {

struct MessageTimeLayout {
	const style::TextStyle &text;
	const style::font &font;
	int height = 0;
	int textShift = 0;
	int iconShift = 0;
};

[[nodiscard]] inline bool UseMessageTimeSize(
		const HistoryView::BottomInfo::Data &data,
		not_null<const HistoryView::Element*> view) {
	using HistoryView::Context;
	using Flag = HistoryView::BottomInfo::Data::Flag;
	const auto allowed = Flag::OutLayout | Flag::RepliesContext | Flag::Pinned;
	if (Config::StartupMessageTimeSize() == Config::kDefaultMessageTimeSize
		|| (data.flags & ~allowed)
		|| !data.author.isEmpty()
		|| data.effectId
		|| data.stars
		|| data.tonStake
		|| data.scheduleRepeatPeriod) {
		return false;
	}
	const auto context = view->context();
	const auto item = view->data();
	return (context == Context::History
			|| context == Context::Replies
			|| context == Context::Monoforum
			|| context == Context::SavedSublist)
		&& item->isRegular()
		&& !item->isService()
		&& !item->isEphemeral()
		&& !item->isFakeHistoryItem()
		&& !item->emptyText()
		&& !item->media()
		&& !view->media()
		&& !item->Has<HistoryMessageRichPageSource>()
		&& !item->Has<HistoryMessageFactcheck>()
		&& !item->Has<HistoryMessageLogEntryOriginal>()
		&& item->reactions().empty();
}

[[nodiscard]] inline MessageTimeLayout MessageTimeFor(
		const HistoryView::BottomInfo::Data &data) {
	using Flag = HistoryView::BottomInfo::Data::Flag;
	const auto stock = st::msgDateFont->height;
	if (!(data.flags & Flag::EntinyPlainTime)) {
		return { st::msgDateTextStyle, st::msgDateFont, stock };
	}
	static const auto resized = [] {
		auto result = st::msgDateTextStyle;
		const auto font = result.font;
		result.font = style::font(
			style::ConvertScale(Config::StartupMessageTimeSize()),
			font->flags(),
			font->family());
		return result;
	}();
	const auto &text = (data.flags & Flag::EntinyNarrowTime)
		? st::msgDateTextStyle
		: resized;
	const auto height = std::max(stock, resized.font->height);
	return {
		text,
		text.font,
		height,
		(height - text.font->height) / 2,
		(height - stock) / 2,
	};
}

} // namespace Entiny::Chats

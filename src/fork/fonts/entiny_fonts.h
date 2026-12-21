#pragma once

#include <QtCore/QString>
#include <QtGui/QFont>

#include <optional>
#include <vector>

namespace Entiny::Fonts {

struct AxisRange {
	QFont::Tag tag;
	float min = 0.f;
	float def = 0.f;
	float max = 0.f;
};

struct FontInfo {
	QString path;
	QString family;
	int appFontId = -1;
	std::vector<AxisRange> axes;

	[[nodiscard]] bool isVariable() const {
		return !axes.empty();
	}
	[[nodiscard]] const AxisRange *axis(QFont::Tag tag) const;
};

enum class WeightSlot {
	Regular,
	Semibold,
	Bold,
};

struct WeightMapping {
	float regular = 400.f;
	float semibold = 600.f;
	float bold = 700.f;
};

[[nodiscard]] bool IsSupportedFontPath(const QString &path);
[[nodiscard]] std::optional<FontInfo> InspectFontFile(const QString &path);
[[nodiscard]] QString DescribeAxes(const std::vector<AxisRange> &axes);

void ApplyVariableAxes(
	QFont &font,
	const FontInfo &info,
	WeightSlot slot,
	bool italic,
	int pixelSize,
	const WeightMapping &weights = {});

void ApplyStartupFonts();

[[nodiscard]] const FontInfo *ActiveAppFont();
[[nodiscard]] const FontInfo *ActiveMonospaceFont();

} // namespace Entiny::Fonts

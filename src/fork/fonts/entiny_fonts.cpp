#include "entiny/fonts/entiny_fonts.h"

#include "entiny/config/entiny_config.h"
#include "logs.h"
#include "ui/style/style_core_font.h"
#include "ui/text/text_shaper.h"

#include <QtCore/QByteArray>
#include <QtCore/QFileInfo>
#include <QtCore/QtEndian>
#include <QtGui/QFontDatabase>
#include <QtGui/QFontInfo>
#include <QtGui/QFontVariableAxis>
#include <QtGui/QGuiApplication>
#include <QtGui/QRawFont>

#include <algorithm>
#include <cmath>

namespace Entiny::Fonts {
namespace {

std::optional<FontInfo> ActiveApp;
std::optional<FontInfo> ActiveMono;

[[nodiscard]] float ReadFixed1616(const uchar *data) {
	const auto raw = qFromBigEndian<qint32>(data);
	return float(raw) / 65536.f;
}

// entiny: QFontInfo::variableAxes can be empty before rasterization on some backends, so fall back to raw fvar.
[[nodiscard]] std::vector<AxisRange> ParseFvarTable(const QByteArray &fvar) {
	auto result = std::vector<AxisRange>();
	if (fvar.size() < 16) {
		return result;
	}
	const auto bytes = reinterpret_cast<const uchar *>(fvar.constData());
	const auto axesOffset = qFromBigEndian<quint16>(bytes + 4);
	const auto axisCount = qFromBigEndian<quint16>(bytes + 8);
	const auto axisSize = qFromBigEndian<quint16>(bytes + 10);
	if (axisSize < 20 || axisCount == 0) {
		return result;
	}
	const auto endOffset = qint64(axesOffset) + qint64(axisCount) * qint64(axisSize);
	if (endOffset > fvar.size()) {
		return result;
	}
	result.reserve(axisCount);
	for (auto i = 0; i != axisCount; ++i) {
		const auto entry = bytes + axesOffset + i * axisSize;
		const auto tagValue = qFromBigEndian<quint32>(entry);
		const auto tag = QFont::Tag::fromValue(tagValue);
		if (!tag) {
			continue;
		}
		const auto minVal = ReadFixed1616(entry + 4);
		const auto defVal = ReadFixed1616(entry + 8);
		const auto maxVal = ReadFixed1616(entry + 12);
		if (minVal <= maxVal) {
			result.push_back({
				.tag = *tag,
				.min = minVal,
				.def = std::clamp(defVal, minVal, maxVal),
				.max = maxVal,
			});
		}
	}
	return result;
}

[[nodiscard]] std::vector<AxisRange> ReadVariableAxes(const QString &family) {
	auto result = std::vector<AxisRange>();
	const auto probe = QFont(family);
	const auto qtAxes = QFontInfo(probe).variableAxes();
	if (!qtAxes.isEmpty()) {
		result.reserve(qtAxes.size());
		for (const auto &axis : qtAxes) {
			if (!axis.tag().isValid()) {
				continue;
			}
			const auto minVal = float(axis.minimumValue());
			const auto maxVal = float(axis.maximumValue());
			const auto defVal = float(axis.defaultValue());
			if (minVal <= maxVal) {
				result.push_back({
					.tag = axis.tag(),
					.min = minVal,
					.def = std::clamp(defVal, minVal, maxVal),
					.max = maxVal,
				});
			}
		}
		if (!result.empty()) {
			return result;
		}
	}
	const auto raw = QRawFont::fromFont(probe);
	if (!raw.isValid()) {
		return result;
	}
	return ParseFvarTable(raw.fontTable("fvar"));
}

[[nodiscard]] std::optional<FontInfo> LoadFontFile(
		const QString &path,
		bool keepLoaded) {
	if (!IsSupportedFontPath(path)) {
		return std::nullopt;
	}
	const auto fi = QFileInfo(path);
	if (!fi.exists() || !fi.isFile()) {
		return std::nullopt;
	}
	const auto fontPath = keepLoaded
		? Ui::Text::FontPath(fi.absoluteFilePath())
		: fi.absoluteFilePath();
	if (fontPath.isEmpty()) {
		return std::nullopt;
	}
	const auto id = QFontDatabase::addApplicationFont(fontPath);
	if (id < 0) {
		return std::nullopt;
	}
	const auto families = QFontDatabase::applicationFontFamilies(id);
	if (families.isEmpty()) {
		QFontDatabase::removeApplicationFont(id);
		return std::nullopt;
	}
	const auto family = families.front();
	auto info = FontInfo{
		.path = fi.absoluteFilePath(),
		.family = family,
		.appFontId = keepLoaded ? id : -1,
		.axes = ReadVariableAxes(family),
	};
	if (!keepLoaded) {
		QFontDatabase::removeApplicationFont(id);
	}
	return info;
}

void ResolveVariableFont(
		QFont &font,
		style::FontFlags flags,
		int pixelSize) {
	const auto monospace = (flags & style::FontFlag::Monospace) != 0;
	const auto &target = monospace ? ActiveMono : ActiveApp;
	if (!target || !target->isVariable()) {
		return;
	}
	if (font.family().compare(target->family, Qt::CaseInsensitive) != 0) {
		return;
	}
	const auto slot = (!monospace && (flags & style::FontFlag::Bold))
		? WeightSlot::Semibold
		: WeightSlot::Regular;
	const auto italic = !monospace && ((flags & style::FontFlag::Italic) != 0);
	ApplyVariableAxes(font, *target, slot, italic, pixelSize);
}

} // namespace

const AxisRange *FontInfo::axis(QFont::Tag tag) const {
	for (const auto &entry : axes) {
		if (entry.tag == tag) {
			return &entry;
		}
	}
	return nullptr;
}

bool IsSupportedFontPath(const QString &path) {
	if (path.trimmed().isEmpty()) {
		return false;
	}
	const auto ext = QFileInfo(path).suffix().toLower();
	return (ext == u"ttf"_q) || (ext == u"otf"_q) || (ext == u"ttc"_q);
}

std::optional<FontInfo> InspectFontFile(const QString &path) {
	return LoadFontFile(path, false);
}

QString DescribeAxes(const std::vector<AxisRange> &axes) {
	if (axes.empty()) {
		return QString();
	}
	auto parts = QStringList();
	parts.reserve(int(axes.size()));
	for (const auto &axis : axes) {
		const auto tag = QString::fromLatin1(axis.tag.toString());
		parts.push_back(u"%1 %2-%3"_q
			.arg(tag)
			.arg(int(std::lround(axis.min)))
			.arg(int(std::lround(axis.max))));
	}
	return parts.join(u", "_q);
}

void ApplyVariableAxes(
		QFont &font,
		const FontInfo &info,
		WeightSlot slot,
		bool italic,
		int pixelSize,
		const WeightMapping &weights) {
	if (!info.isVariable()) {
		return;
	}
	if (const auto wght = info.axis(QFont::Tag("wght"))) {
		const auto reg = std::clamp(weights.regular, wght->min, wght->max);
		auto desired = weights.regular;
		if (slot == WeightSlot::Semibold) {
			desired = weights.semibold;
		} else if (slot == WeightSlot::Bold) {
			desired = weights.bold;
		}
		auto value = std::clamp(desired, wght->min, wght->max);
		// entiny: emphasis must stay heavier than regular when a font's wght floor exceeds 400.
		if (slot != WeightSlot::Regular && value <= reg && reg < wght->max) {
			value = std::min(wght->max, reg + (desired - weights.regular));
		}
		font.setVariableAxis(QFont::Tag("wght"), value);
		font.setWeight(QFont::Weight(
			std::clamp(int(std::lround(value)), 1, 1000)));
	}
	if (const auto wdth = info.axis(QFont::Tag("wdth"))) {
		font.setVariableAxis(
			QFont::Tag("wdth"),
			std::clamp(wdth->def, wdth->min, wdth->max));
	}
	if (pixelSize > 0) {
		if (const auto opsz = info.axis(QFont::Tag("opsz"))) {
			font.setVariableAxis(
				QFont::Tag("opsz"),
				std::clamp(float(pixelSize), opsz->min, opsz->max));
		}
	}
	if (const auto ital = info.axis(QFont::Tag("ital"))) {
		font.setVariableAxis(
			QFont::Tag("ital"),
			italic ? ital->max : ital->min);
	} else if (const auto slnt = info.axis(QFont::Tag("slnt"))) {
		const auto value = italic
			? ((slnt->min < 0.f)
				? std::clamp(-10.f, slnt->min, slnt->max)
				: slnt->max)
			: std::clamp(0.f, slnt->min, slnt->max);
		font.setVariableAxis(QFont::Tag("slnt"), value);
	}
}

void ApplyStartupFonts() {
	auto needHook = false;

	if (Config::CustomAppFont.current()) {
		const auto path = Config::CustomAppFontPath();
		if (auto loaded = LoadFontFile(path, true)) {
			ActiveApp = std::move(*loaded);
			style::SetCustomFont(ActiveApp->family);
			auto font = QGuiApplication::font();
			font.setFamily(ActiveApp->family);
			if (ActiveApp->isVariable()) {
				ApplyVariableAxes(
					font,
					*ActiveApp,
					WeightSlot::Regular,
					false,
					font.pixelSize());
				needHook = true;
			}
			QGuiApplication::setFont(font);
		} else if (!path.isEmpty()) {
			LOG(("Entiny Fonts: failed to load app font '%1', falling back.").arg(path));
		}
	}

	if (Config::CustomMonospaceFont.current()) {
		const auto path = Config::CustomMonospaceFontPath();
		if (auto loaded = LoadFontFile(path, true)) {
			ActiveMono = std::move(*loaded);
			style::SetCustomMonospaceFont(ActiveMono->family);
			if (ActiveMono->isVariable()) {
				needHook = true;
			}
		} else if (!path.isEmpty()) {
			LOG(("Entiny Fonts: failed to load monospace font '%1', falling back.").arg(path));
		}
	}

	if (needHook) {
		style::SetFontResolveHook(&ResolveVariableFont);
	}
}

const FontInfo *ActiveAppFont() {
	return ActiveApp ? &*ActiveApp : nullptr;
}

const FontInfo *ActiveMonospaceFont() {
	return ActiveMono ? &*ActiveMono : nullptr;
}

} // namespace Entiny::Fonts

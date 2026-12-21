#include "entiny/fonts/entiny_fonts_settings.h"

#include "core/file_utilities.h"
#include "entiny/config/entiny_config.h"
#include "entiny/fonts/entiny_fonts.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "lang/lang_keys.h"
#include "settings/settings_builder.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_settings.h"

#include <QtCore/QFileInfo>
#include <QtCore/QPointer>
#include <rpl/variable.h>

namespace Entiny::Fonts {
namespace {

[[nodiscard]] QString FontLabelForPath(const QString &path) {
	if (path.isEmpty()) {
		return tr::lng_entiny_fonts_not_selected(tr::now);
	}
	return QFileInfo(path).fileName();
}

void PickFontFile(
		QPointer<QWidget> parent,
		Window::SessionController *window,
		Fn<void(const QString &)> save,
		Fn<void(const QString &)> updateLabel) {
	const auto filter = tr::lng_entiny_fonts_file_filter(tr::now);
	FileDialog::GetOpenPath(
		parent,
		tr::lng_entiny_fonts_choose_title(tr::now),
		filter,
		[=](FileDialog::OpenResult &&result) {
			if (result.paths.isEmpty()) {
				return;
			}
			const auto path = result.paths.front();
			const auto info = InspectFontFile(path);
			if (!info) {
				if (parent && window) {
					window->showToast(tr::lng_entiny_fonts_invalid(tr::now));
				}
				return;
			}
			save(info->path);
			updateLabel(FontLabelForPath(info->path));
			if (parent && window) {
				const auto axes = DescribeAxes(info->axes);
				const auto text = axes.isEmpty()
					? tr::lng_entiny_fonts_loaded_static(
						tr::now,
						lt_name,
						info->family)
					: tr::lng_entiny_fonts_loaded_variable(
						tr::now,
						lt_name,
						info->family,
						lt_axes,
						axes);
				window->showToast(text);
			}
		});
}

} // namespace

void BuildFontsSettings(Settings::Builder::SectionBuilder &builder) {
	const auto window = builder.controller();
	const auto container = builder.container();
	const auto appLabel = std::make_shared<rpl::variable<QString>>(
		FontLabelForPath(Config::CustomAppFontPath()));
	const auto monoLabel = std::make_shared<rpl::variable<QString>>(
		FontLabelForPath(Config::CustomMonospaceFontPath()));

	builder.addSubsectionTitle(tr::lng_entiny_fonts_section());

	Settings::AddEntinyToggle(
		builder,
		u"entiny/custom-app-font"_q,
		tr::lng_entiny_custom_app_font(),
		Config::CustomAppFont);
	builder.addButton({
		.id = u"entiny/custom-app-font-pick"_q,
		.title = tr::lng_entiny_custom_app_font_pick(),
		.st = &st::settingsButtonNoIcon,
		.label = appLabel->value(),
		.onClick = [=] {
			PickFontFile(
				QPointer<QWidget>(container),
				window,
				&Config::SetCustomAppFontPath,
				[=](const QString &label) { *appLabel = label; });
		},
		.shown = Config::CustomAppFont.value(),
	});
	builder.addButton({
		.id = u"entiny/custom-app-font-reset"_q,
		.title = tr::lng_entiny_custom_app_font_reset(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			Config::SetCustomAppFontPath(QString());
			*appLabel = FontLabelForPath(QString());
		},
		.shown = Config::CustomAppFont.value(),
	});

	Settings::AddEntinyToggle(
		builder,
		u"entiny/custom-monospace-font"_q,
		tr::lng_entiny_custom_monospace_font(),
		Config::CustomMonospaceFont);
	builder.addButton({
		.id = u"entiny/custom-monospace-font-pick"_q,
		.title = tr::lng_entiny_custom_monospace_font_pick(),
		.st = &st::settingsButtonNoIcon,
		.label = monoLabel->value(),
		.onClick = [=] {
			PickFontFile(
				QPointer<QWidget>(container),
				window,
				&Config::SetCustomMonospaceFontPath,
				[=](const QString &label) { *monoLabel = label; });
		},
		.shown = Config::CustomMonospaceFont.value(),
	});
	builder.addButton({
		.id = u"entiny/custom-monospace-font-reset"_q,
		.title = tr::lng_entiny_custom_monospace_font_reset(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			Config::SetCustomMonospaceFontPath(QString());
			*monoLabel = FontLabelForPath(QString());
		},
		.shown = Config::CustomMonospaceFont.value(),
	});

	builder.addDividerText(tr::lng_entiny_fonts_restart_note());
	builder.addSkip();
}

} // namespace Entiny::Fonts

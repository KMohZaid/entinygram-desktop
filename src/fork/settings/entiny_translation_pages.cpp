#include "entiny/settings/entiny_page_builders.h"

#include "entiny/config/entiny_config.h"
#include "entiny/settings/entiny_chats_settings.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "entiny/translate/entiny_ai_profiles.h"
#include "entiny/translate/entiny_draft_translation.h"
#include "entiny/translate/entiny_glossary.h"
#include "entiny/translate/entiny_glossary_plugin.h"
#include "lang/lang_keys.h"
#include "settings/settings_builder.h"
#include "ui/boxes/confirm_box.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/layers/generic_box.h"
#include "window/window_session_controller.h"
#include "styles/style_entiny_settings.h"
#include "styles/style_settings.h"

namespace Settings::EntinyPages {

using Builder::SectionBuilder;

namespace Config = ::Entiny::Config;

namespace {

void RequestExternalHttpConsent(
		not_null<Window::SessionController*> controller,
		Fn<void()> enabled) {
	controller->show(Ui::MakeConfirmBox({
		.text = tr::lng_entiny_external_http_warning(),
		.confirmed = [=](Fn<void()> close) {
			close();
			Config::SetExternalHttpAllowed(true);
			enabled();
		},
		.confirmText = tr::lng_allow_bot(),
	}));
}

} // namespace

void BuildAi(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addSkip();
	builder.addButton({
		.id = u"entiny/ai-provider-profiles"_q,
		.title = tr::lng_entiny_ai_profiles(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] { controller->show(Box(::Entiny::AiProfiles::Show, controller)); },
	});
	builder.addSectionButton({
		.title = tr::lng_entiny_translator(),
		.targetSection = EntinyTranslatorId(),
		.icon = { &st::entinyIconTranslator },
	});
	builder.addSkip();
}

void BuildTranslator(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/free-translation"_q,
		tr::lng_entiny_free_translation(),
		Config::FreeChatTranslation);
	builder.addButton({
		.id = u"entiny/external-http-consent"_q,
		.title = tr::lng_entiny_external_http(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([=](not_null<Ui::GenericBox*> box) {
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_external_http(),
					.options = {
						tr::lng_entiny_external_http_off(tr::now),
						tr::lng_allow_bot(tr::now),
					},
					.initialSelection = Config::ExternalHttpAllowed() ? 1 : 0,
					.callback = [=](int index) {
						if (index == 0) {
							Config::SetExternalHttpAllowed(false);
							Config::GoogleTranslation.set(false);
						} else if (!Config::ExternalHttpAllowed()) {
							RequestExternalHttpConsent(controller, [] {});
						}
					},
				});
			}));
		},
	});
	builder.addButton({
		.id = u"entiny/translation-provider"_q,
		.title = tr::lng_entiny_translation_provider(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([=](not_null<Ui::GenericBox*> box) {
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_translation_provider(),
					.options = {
						tr::lng_entiny_translation_stock(tr::now),
						tr::lng_entiny_translation_google(tr::now),
					},
					.initialSelection = Config::GoogleTranslation.current() ? 1 : 0,
					.callback = [=](int index) {
						if (index == 0) {
							Config::GoogleTranslation.set(false);
						} else if (Config::ExternalHttpAllowed()) {
							Config::GoogleTranslation.set(true);
						} else {
							RequestExternalHttpConsent(controller, [] {
								Config::GoogleTranslation.set(true);
							});
						}
					},
				});
			}));
		},
	});
	AddEntinyToggle(
		builder,
		u"entiny/translate-on-send"_q,
		tr::lng_entiny_translate_on_send(),
		Config::TranslateOnSend);
	AddEntinyToggle(
		builder,
		u"entiny/input-translate"_q,
		tr::lng_entiny_input_translate(),
		Config::InputTranslate);
	const auto outgoingEnabled = [] {
		return rpl::combine(
			Config::TranslateOnSend.value(),
			Config::InputTranslate.value(),
			[](bool send, bool input) { return send || input; });
	};
	builder.addButton({
		.id = u"entiny/outgoing-translation-language"_q,
		.title = tr::lng_entiny_outgoing_translation_language(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			::Entiny::DraftTranslation::ChooseLanguage(controller);
		},
		.shown = outgoingEnabled(),
	});
	AddEntinyToggle(
		builder,
		u"entiny/translate-chat-controls"_q,
		tr::lng_entiny_translate_chat_controls(),
		Config::TranslateChatControls,
		outgoingEnabled());
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/translation-glossary"_q,
		tr::lng_entiny_translation_glossary(),
		Config::TranslationGlossary);
	builder.addButton({
		.id = u"entiny/glossary-edit"_q,
		.title = tr::lng_entiny_glossary_edit(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(::Entiny::Glossary::Edit, controller));
		},
	});
	builder.addButton({
		.id = u"entiny/glossary-plugin"_q,
		.title = tr::lng_entiny_glossary_plugin(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] { ::Entiny::ShowGlossaryPlugin(controller); },
	});
	builder.addSkip();
}

} // namespace Settings::EntinyPages

#include "entiny/translate/entiny_draft_translation.h"

#include "core/application.h"
#include "core/core_settings.h"
#include "data/data_chat_participant_status.h"
#include "data/data_peer.h"
#include "data/data_premium_limits.h"
#include "data/data_session.h"
#include "entiny/config/entiny_config.h"
#include "entiny/translate/entiny_glossary.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"
#include "lang/lang_keys.h"
#include "lang/translate_provider.h"
#include "styles/style_layers.h"
#include "ui/boxes/choose_language_box.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/popup_menu.h"
#include "styles/style_menu_icons.h"

#include <algorithm>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtGui/QTextCursor>
#include "window/window_session_controller.h"

#ifndef TDESKTOP_DISABLE_SPELLCHECK
#include "spellcheck/platform/platform_language.h"
#endif

namespace Entiny::DraftTranslation {
namespace {

const auto kLanguage = u"outgoing_translation_language"_q;
const auto kChatLanguages = u"outgoing_chat_languages_v1"_q;
constexpr auto kMaxChatLanguages = 2048;
constexpr auto kMaxChatLanguageBytes = 128 * 1024;

struct ChatLanguages {
	explicit ChatLanguages(not_null<Main::Session*> session) {
		const auto data = Vault::ReadChecked(session->local(), kChatLanguages);
		if (!data || data->size() > kMaxChatLanguageBytes) {
			return;
		} else if (data->isEmpty()) {
			entries.emplace();
		} else if (const auto json = QJsonDocument::fromJson(*data); json.isObject()
				&& json.object().size() <= kMaxChatLanguages) {
			entries = json.object();
		}
	}

	[[nodiscard]] static QString key(PeerId peer) {
		return QString::number(quint64(peer.value), 16);
	}

	[[nodiscard]] bool canEdit(PeerId peer) const {
		return entries
			&& (entries->size() < kMaxChatLanguages || entries->contains(key(peer)));
	}

	[[nodiscard]] LanguageId get(PeerId peer) const {
		if (!entries) {
			return {};
		}
		const auto code = entries->value(key(peer)).toString();
		if (!code.isEmpty() && code.size() <= 16) {
			static const auto languages = Ui::TranslationLanguages();
			const auto id = LanguageId::FromName(code);
			if (id.name() == code && ranges::contains(languages, id)) {
				return id;
			}
		}
		return {};
	}

	void set(not_null<Main::Session*> session, PeerId peer, LanguageId id) {
		if (!canEdit(peer) || get(peer) == id) {
			return;
		}
		auto updated = *entries;
		if (id) {
			updated.insert(key(peer), id.name());
		} else {
			updated.remove(key(peer));
		}
		const auto bytes = QJsonDocument(updated).toJson(QJsonDocument::Compact);
		if (bytes.size() <= kMaxChatLanguageBytes) {
			Vault::Write(session->local(), kChatLanguages, bytes);
			entries = std::move(updated);
		}
	}

	void save() {
	}

	std::optional<QJsonObject> entries;
};

[[nodiscard]] bool ChatControlsEnabled() {
	return Config::TranslateChatControls.current()
		&& (Config::InputTranslate.current() || Config::TranslateOnSend.current());
}

[[nodiscard]] bool CanSetTarget(not_null<Main::Session*> session, PeerId id) {
	if (!ChatControlsEnabled() || !id) {
		return false;
	}
	const auto peer = session->data().peerLoaded(id);
	return peer
		&& !peer->isSavedHiddenAuthor()
		&& !peer->isBlocked()
		&& !peer->hasSensitiveContent()
		&& peer->allowsForwarding()
		&& peer->computeUnavailableReason().isEmpty()
		&& Data::CanSendTexts(peer, false);
}

struct State {
	explicit State(not_null<Main::Session*> session)
	: code(QString::fromUtf8(Vault::Read(session->local(), kLanguage))) {
	}

	void save() {
	}

	QString code;
	bool pending = false;
};

LanguageId OutgoingLanguage(not_null<Main::Session*> session) {
	const auto &code = Vault::ForSession<State>(session).code;
	return code.isEmpty()
		? Core::App().settings().translateTo()
		: LanguageId::FromName(code);
}

[[nodiscard]] LanguageId TargetLanguage(
		not_null<Main::Session*> session,
		PeerId peer,
		bool preview) {
	if (CanSetTarget(session, peer)) {
		if (const auto target = Vault::ForSession<ChatLanguages>(session).get(peer)) {
			return target;
		}
	}
	const auto fallback = OutgoingLanguage(session);
	return (!fallback && preview) ? LanguageId::FromName(u"en"_q) : fallback;
}

struct Scope {
	bool preview = false;
	bool caption = false;
	bool standalone = true;
	qsizetype padding = 0;
};

void PreviewBox(
		not_null<Ui::GenericBox*> box,
		TextWithTags result,
		Fn<void(TextWithTags)> use,
		bool confirmSend) {
	box->setTitle(confirmSend
		? tr::lng_entiny_translation_glossary()
		: tr::lng_context_translate());
	box->setWidth(st::boxWideWidth);
	const auto label = box->addRow(object_ptr<Ui::FlatLabel>(
		box,
		rpl::single(TextWithEntities{
			result.text,
			TextUtilities::ConvertTextTagsToEntities(result.tags),
		}),
		st::boxLabel));
	label->setBreakEverywhere(true);
	label->setSelectable(true);
	const auto confirmed = box->lifetime().make_state<bool>(false);
	box->addButton(confirmSend ? tr::lng_send_button() : tr::lng_box_ok(), [=] {
		if (*confirmed || !box->isBoxShown()) {
			return;
		}
		*confirmed = true;
		const auto apply = use;
		const auto text = result;
		box->closeBox();
		apply(text);
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

void ProgressBox(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller,
		not_null<PeerData*> peer,
		TextWithTags text,
		LanguageId to,
		Fn<void(TextWithTags)> send,
		Scope scope) {
	const auto session = &controller->session();
	const auto peerId = peer->id;
	const auto preview = scope.preview;
	const auto mask = Glossary::Protect(session, text);
	const auto matched = mask && !mask->replacements.isEmpty();
	const auto failure = [=] {
		box->setTitle(tr::lng_entiny_translation_glossary());
		box->addRow(object_ptr<Ui::FlatLabel>(
			box, tr::lng_entiny_glossary_error(), st::boxLabel));
		box->addButton(tr::lng_close(), [=] { box->closeBox(); });
	};
	if (!mask || (matched && !scope.standalone)) {
		failure();
		return;
	}
	const auto weakController = base::make_weak(controller);
	const auto weakSession = base::make_weak(session);
	const auto external = (matched && peer->allowsForwarding())
		? Ui::ExternalTranslateKey()
		: QString();
	const auto current = [=] {
		const auto owner = weakController.get();
		return owner && weakSession.get() && &owner->session() == session
			&& (preview ? Config::InputTranslate.current() : Config::TranslateOnSend.current())
			&& TargetLanguage(session, peerId, preview) == to
			&& (external.isEmpty() || (Ui::ExternalTranslateKey() == external
				&& session->data().peerLoaded(peerId) == peer.get() && peer->allowsForwarding()))
			&& Glossary::Current(session, *mask);
	};
	if (!current()) {
		failure();
		return;
	}
	const auto limit = [=] {
		const auto limits = Data::PremiumLimits(session);
		const auto size = scope.caption
			? limits.captionLengthCurrent()
			: limits.messageLengthCurrent();
		return scope.padding >= size ? 0 : size - int(scope.padding);
	};
	const auto apply = Fn<void(TextWithTags)>([=](TextWithTags translated) {
		if (current() && (!matched || translated.text.size() <= limit())) {
			send(std::move(translated));
		}
	});
	if (matched && std::ranges::all_of(text.text, [](QChar ch) {
			return ch.isSpace() || ch.isPunct() || ch.category() == QChar::Other_PrivateUse;
		})) {
		auto local = TextWithEntities{ text.text };
		if (!Glossary::Restore(*mask, local, limit())) {
			failure();
			return;
		}
		PreviewBox(box, TextWithTags{ std::move(local.text) }, apply, !preview);
		return;
	}
	box->setTitle(preview ? tr::lng_context_translate() : tr::lng_entiny_translate_on_send());
	box->addRow(object_ptr<Ui::FlatLabel>(
		box, tr::lng_contacts_loading(), st::boxLabel));
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
	auto &state = Vault::ForSession<State>(session);
	state.pending = true;
	const auto cancelled = box->lifetime().make_state<bool>(false);
	box->boxClosing() | rpl::on_next([=] {
		*cancelled = true;
		if (const auto session = weakSession.get()) {
			Vault::ForSession<State>(session).pending = false;
		}
	}, box->lifetime());
	const auto entities = TextUtilities::ConvertTextTagsToEntities(text.tags);
	const auto hasQuote = std::ranges::any_of(entities, [](const EntityInText &entity) {
		return entity.type() == EntityType::Blockquote;
	});
	const auto holder = box->lifetime().make_state<
		std::unique_ptr<Ui::TranslateProvider>>(Ui::CreateTranslateProvider(session, peer->allowsForwarding() && !hasQuote));
	auto request = Ui::PrepareTranslateProviderRequest(
		holder->get(),
		peer,
		MsgId(),
		{
			text.text,
			entities,
		});
	const auto weak = base::make_weak(box.get());
	(*holder)->request(std::move(request), to, [=](
			Ui::TranslateProviderResult result) {
		if (const auto strong = weak.get()) {
			crl::on_main(strong, [=, result = std::move(result)]() mutable {
				if (*cancelled) {
					return;
				}
				strong->closeBox();
				const auto controller = weakController.get();
				if (!controller || !current()) {
					return;
				}
				if (!result.text || result.text->text.trimmed().isEmpty()) {
					controller->showToast(tr::lng_entiny_translate_on_send_error(
						tr::now,
						lt_error,
						tr::lng_translate_box_error(tr::now)));
					return;
				}
				if (matched && (result.error != Ui::TranslateProviderError::None
					|| !Glossary::Restore(*mask, *result.text, limit()))) {
					controller->showToast(tr::lng_entiny_glossary_error(tr::now));
					return;
				}
				auto translated = TextWithTags{
					result.text->text,
					TextUtilities::ConvertEntitiesToTextTags(result.text->entities),
				};
				if (preview || matched) {
					controller->show(Box(PreviewBox, std::move(translated), apply, !preview));
				} else {
					apply(std::move(translated));
				}
			});
		}
	});
}

}

void ChooseLanguage(not_null<Window::SessionController*> controller) {
	const auto session = &controller->session();
	auto selected = std::vector<LanguageId>();
	if (const auto id = OutgoingLanguage(session)) {
		selected.push_back(id);
	}
	controller->show(Box(
		Ui::ChooseLanguageBox,
		tr::lng_entiny_outgoing_translation_language(),
		Fn<void(std::vector<LanguageId>)>([=](std::vector<LanguageId> ids) {
			if (ids.empty()) {
				return;
			}
			auto &state = Vault::ForSession<State>(session);
			state.code = ids.front().twoLetterCode();
			Vault::Write(session->local(), kLanguage, state.code.toUtf8());
		}),
		std::move(selected),
		false,
		nullptr));
}

void AddChatLanguageAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		Fn<PeerData*()> peer) {
	if (!ChatControlsEnabled() || Config::StreamerMode.current()) {
		return;
	}
	const auto current = peer();
	const auto session = &controller->session();
	if (!current || &current->session() != session || !CanSetTarget(session, current->id)) {
		return;
	}
	const auto id = current->id;
	auto &store = Vault::ForSession<ChatLanguages>(session);
	if (!store.canEdit(id)) {
		return;
	}
	const auto custom = store.get(id);
	const auto target = custom ? custom : OutgoingLanguage(session);
	const auto weak = base::make_weak(controller);
	const auto valid = [=, owner = base::make_weak(session)] {
		return owner.get() && weak.get() && &weak.get()->session() == session
			&& peer() == current && !Config::StreamerMode.current()
			&& CanSetTarget(session, id)
			&& Vault::ForSession<ChatLanguages>(session).get(id) == custom
			&& (custom || OutgoingLanguage(session) == target);
	};
	const auto title = tr::lng_entiny_chat_outgoing_language(tr::now)
		+ (target ? u" · "_q + target.twoLetterCode().toUpper() : QString());
	menu->addAction(title, [=] {
		if (!valid()) {
			return;
		}
		controller->show(Box([=](not_null<Ui::GenericBox*> box) {
			auto selected = std::vector<LanguageId>();
			if (target) {
				selected.push_back(target);
			}
			Ui::ChooseLanguageBox(box, tr::lng_entiny_chat_outgoing_language(),
				[=](std::vector<LanguageId> ids) {
					if (!ids.empty() && valid()) {
						Vault::ForSession<ChatLanguages>(session).set(session, id, ids.front());
					}
				}, std::move(selected), false, nullptr);
			if (custom) {
				box->addLeftButton(tr::lng_entiny_chat_outgoing_default(), [=] {
					if (valid()) {
						Vault::ForSession<ChatLanguages>(session).set(session, id, {});
					}
					box->closeBox();
				});
			}
		}));
	}, &st::menuIconTranslate);
}

void AddInputAction(
		not_null<Window::SessionController*> controller,
		not_null<Ui::InputField*> field,
		Fn<PeerData*()> peer,
		bool caption) {
	const auto owner = base::make_weak(controller);
	field->addContextMenuHook([=](Ui::InputField::ContextMenuRequest request) {
		if (!owner.get() || (!ChatControlsEnabled()
				&& (!Config::InputTranslate.current() || field->empty()))) {
			return;
		}
		const auto current = peer();
		if (!current || &current->session() != &controller->session()) {
			return;
		}
		const auto active = [=, weak = base::make_weak(field)] {
			return (weak.get() && owner.get() && peer() == current) ? current : nullptr;
		};
		request.customizePopupMenu([=](not_null<Ui::PopupMenu*> popup) {
			if (!active()) {
				return;
			}
			AddChatLanguageAction(popup, controller, active);
			if (!Config::InputTranslate.current() || field->empty()) {
				return;
			}
			const auto cursor = field->textCursor();
			const auto select = cursor.hasSelection();
			popup->addAction((select
				? tr::lng_context_translate_selected
				: tr::lng_context_translate)(tr::now), crl::guard(field, [=] {
				if (!active() || !Config::InputTranslate.current()) {
					return;
				}
				const auto session = &controller->session();
				if (Vault::ForSession<State>(session).pending) {
					return;
				}
				const auto before = select ? field->getTextWithTagsPart(
					0, cursor.selectionStart()) : TextWithTags();
				const auto after = select ? field->getTextWithTagsPart(
					cursor.selectionEnd()) : TextWithTags();
				const auto original = field->getTextWithTags();
				const auto part = select ? field->getTextWithTagsPart(
					cursor.selectionStart(), cursor.selectionEnd()) : original;
				if (part.text.trimmed().isEmpty()) {
					return;
				}
				const auto to = TargetLanguage(session, current->id, true);
				const auto apply = crl::guard(field, [=](TextWithTags result) {
					if (peer() != current || field->getTextWithTags() != original) {
						return;
					}
					auto replaced = before;
					const auto append = [&](const TextWithTags &part) {
						const auto offset = int(replaced.text.size());
						replaced.text += part.text;
						for (auto tag : part.tags) {
							tag.offset += offset;
							replaced.tags.push_back(std::move(tag));
						}
					};
					append(result);
					append(after);
					field->setTextWithTags(replaced);
				});
				controller->show(Box(
					ProgressBox,
					controller,
					current,
					part,
					to,
					Fn<void(TextWithTags)>(apply),
					Scope{
						.preview = true,
						.caption = caption,
						.standalone = !select || (original.tags.isEmpty()
							&& (before.text.isEmpty() || before.text.back().isSpace())
							&& (after.text.isEmpty() || after.text.front().isSpace())),
						.padding = before.text.size() + after.text.size(),
					}));
			}), &st::menuIconTranslate);
		});
	});
}

bool InterceptSend(
		not_null<Window::SessionController*> controller,
		not_null<PeerData*> peer,
		const TextWithTags &text,
		Fn<void(TextWithTags)> send,
		bool caption) {
	if (!Config::TranslateOnSend.current()) {
		return false;
	}
	const auto content = QStringView(text.text).trimmed();
	if (content.isEmpty() || content.startsWith(u'/')) {
		return false;
	}
	const auto session = &controller->session();
	if (&peer->session() != session) {
		return true;
	}
	const auto to = TargetLanguage(session, peer->id, false);
	if (!to) {
		return false;
	}
#ifndef TDESKTOP_DISABLE_SPELLCHECK
	const auto detected = Platform::Language::Recognize(content);
	if (detected.known() && detected == to) {
		return false;
	}
#endif
	if (Vault::ForSession<State>(session).pending) {
		controller->showToast(tr::lng_entiny_translation_in_progress(tr::now));
		return true;
	}
	controller->show(Box(
		ProgressBox, controller, peer, text, to, std::move(send), Scope{ .caption = caption }));
	return true;
}

}

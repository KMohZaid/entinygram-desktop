#include "entiny/privacy/entiny_shadow_ban_settings.h"

#include "data/data_peer.h"
#include "data/data_session.h"
#include "entiny/config/entiny_config.h"
#include "entiny/privacy/entiny_shadow_ban.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "settings/settings_builder.h"
#include "ui/boxes/confirm_box.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_settings.h"

namespace Entiny::ShadowBan {

void AddListButton(Settings::Builder::SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addButton({
		.id = u"entiny/shadow-ban-list"_q,
		.title = tr::lng_entiny_shadow_ban_list(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(ShowListBox, controller));
		},
		.shown = Config::ShadowBan.value(),
	});
}

void ShowListBox(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller) {
	const auto session = &controller->session();
	box->setTitle(tr::lng_entiny_shadow_ban_list());
	box->setWidth(st::boxWideWidth);
	const auto rows = box->addRow(object_ptr<Ui::VerticalLayout>(box));

	const auto update = [=] {
		rows->clear();
		const auto ids = List(session);
		if (ids.empty()) {
			rows->add(object_ptr<Ui::FlatLabel>(
				rows,
				tr::lng_entiny_shadow_ban_empty(),
				st::boxLabel));
			return;
		}
		rows->add(object_ptr<Ui::FlatLabel>(
			rows,
			tr::lng_entiny_shadow_ban_list_info(),
			st::boxLabel));
		for (const auto peerId : ids) {
			const auto peer = session->data().peerLoaded(peerId);
			const auto label = (peer && !peer->name().isEmpty())
				? peer->name()
				: (u"ID "_q + QString::number(peerId.value));
			if (peer) {
				const auto open = rows->add(
					object_ptr<Ui::LinkButton>(rows, label));
				open->setClickedCallback([=] {
					box->closeBox();
					controller->showPeerInfo(peer);
				});
			} else {
				rows->add(object_ptr<Ui::FlatLabel>(rows, label, st::boxLabel));
			}
			const auto remove = rows->add(object_ptr<Ui::LinkButton>(
				rows,
				tr::lng_entiny_shadow_ban_unban(tr::now)));
			remove->setClickedCallback([=] {
				crl::on_main(box, [=] {
					if (Remove(session, peerId)) {
						controller->showToast(tr::lng_entiny_shadow_ban_removed(
							tr::now,
							lt_name,
							label));
					}
				});
			});
		}
		const auto clear = rows->add(object_ptr<Ui::LinkButton>(
			rows,
			tr::lng_entiny_shadow_ban_clear_all(tr::now)));
		clear->setClickedCallback([=] {
			controller->show(Ui::MakeConfirmBox({
				.text = tr::lng_entiny_shadow_ban_clear_confirm(),
				.confirmed = [=](Fn<void()> close) {
					close();
					Clear(session);
				},
				.confirmText = tr::lng_box_delete(),
			}));
		});
	};

	Changes(session) | rpl::on_next(update, box->lifetime());
	box->addButton(tr::lng_close(), [=] { box->closeBox(); });
	update();
}

} // namespace Entiny::ShadowBan

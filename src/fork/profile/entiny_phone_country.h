#pragma once

#include "countries/countries_instance.h"
#include "data/data_user.h"
#include "entiny/config/entiny_config.h"
#include "info/profile/info_profile_values.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "main/main_session_settings.h"
#include "ui/text/text_entity.h"

#include <rpl/combine.h>
#include <rpl/range.h>

#include <QtCore/QStringView>

namespace Entiny::PhoneCountry {
namespace details {

[[nodiscard]] inline bool IsPhoneNumber(QStringView digits) {
	if (digits.size() < 5 || digits.size() > 15) {
		return false;
	}
	for (const auto digit : digits) {
		if (digit < '0' || digit > '9') {
			return false;
		}
	}
	return (digits.front() != '1' && digits.front() != '7')
		|| digits.size() == 11;
}

[[nodiscard]] inline QString Region(QStringView digits) {
	const auto &countries = Countries::Instance().list();
	const auto *best = static_cast<const Countries::Info*>(nullptr);
	auto bestCode = QStringView();
	auto bestLength = qsizetype(0);
	auto hasPrefix = false;
	auto tied = false;
	for (const auto &country : countries) {
		for (const auto &entry : country.codes) {
			const auto code = QStringView(entry.callingCode);
			if (code.isEmpty() || !digits.startsWith(code)) {
				continue;
			}
			const auto local = digits.mid(code.size());
			const auto consider = [&](QStringView prefix) {
				if (local.size() <= prefix.size() || !local.startsWith(prefix)) {
					return;
				}
				const auto length = code.size() + prefix.size();
				if (length > bestLength) {
					best = &country;
					bestCode = code;
					bestLength = length;
					hasPrefix = !prefix.isEmpty();
					tied = false;
				} else if (length == bestLength && best->iso2 != country.iso2) {
					tied = true;
				}
			};
			if (entry.prefixes.empty()) {
				consider({});
			}
			for (const auto &prefix : entry.prefixes) {
				consider(QStringView(prefix));
			}
		}
	}
	if (!best || tied || best->isHidden) {
		return {};
	}
	if (!hasPrefix) {
		if (bestCode == u"1" || bestCode == u"7") {
			return {};
		}
		for (const auto &country : countries) {
			if (country.iso2 == best->iso2) {
				continue;
			}
			for (const auto &entry : country.codes) {
				if (QStringView(entry.callingCode) == bestCode) {
					return {};
				}
			}
		}
	}
	return best->iso2;
}

} // namespace details

[[nodiscard]] inline rpl::producer<QString> ProfileLabel(not_null<UserData*> user) {
	const auto hidden = [=]() -> rpl::producer<bool> {
		if (user->isSelf()) {
			return user->session().settings().phoneNumberHiddenValue();
		}
		return rpl::single(false);
	};
	return rpl::combine(
		tr::lng_info_mobile_label(),
		tr::lng_wallet_chip_number(),
		Info::Profile::PhoneValue(user),
		Config::PhoneCountry.value(),
		Config::StreamerMode.value(),
		hidden()
	) | rpl::map([=](
			const QString &label,
			const QString &anonymous,
			const TextWithEntities &visible,
			bool enabled,
			bool streamer,
			bool masked) {
		if (!enabled || streamer || masked || visible.text.isEmpty()) {
			return label;
		}
		const auto digits = QStringView(user->phone());
		if (!details::IsPhoneNumber(digits)) {
			return label;
		}
		if (digits.size() == 11 && digits.startsWith(u"888")) {
			return anonymous;
		}
		const auto &countries = Countries::Instance();
		const auto iso = details::Region(digits);
		const auto name = countries.countryNameByISO2(iso);
		const auto flag = countries.flagEmojiByISO2(iso);
		return (name.isEmpty() || flag.isEmpty()) ? label : (flag + u' ' + name);
	});
}

} // namespace Entiny::PhoneCountry

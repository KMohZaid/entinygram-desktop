#include "entiny/chats/entiny_calculator.h"

#include "base/basic_types.h"
#include "entiny/config/entiny_config.h"
#include "ui/text/text_entity.h"

#include <cmath>
#include <numbers>
#include <optional>

namespace Entiny::Chats {
namespace {

constexpr auto kMaxLength = 200;
constexpr auto kMaxDepth = 64;

struct Operand {
	double value = 0.;
	bool percent = false;
};

class Parser final {
public:
	explicit Parser(QStringView source) : _rest(source) {
	}

	[[nodiscard]] std::optional<double> evaluate() {
		const auto value = sum();
		skipSpaces();
		if (!_valid || !_operation || !_rest.isEmpty() || !std::isfinite(value)) {
			return std::nullopt;
		}
		return value;
	}

private:
	void skipSpaces() {
		while (!_rest.isEmpty() && _rest.front().isSpace()) {
			_rest = _rest.sliced(1);
		}
	}

	QChar take(QStringView choices) {
		skipSpaces();
		if (!_valid || _rest.isEmpty() || !choices.contains(_rest.front())) {
			return QChar();
		}
		const auto result = _rest.front();
		_rest = _rest.sliced(1);
		return result;
	}

	double sum() {
		auto result = product().value;
		while (true) {
			const auto op = take(u"+-\u2212");
			if (op.isNull()) {
				return result;
			}
			_operation = true;
			const auto term = product();
			const auto amount = term.percent ? result * term.value : term.value;
			result += (op == u'+') ? amount : -amount;
		}
	}

	Operand product() {
		auto result = unary();
		while (true) {
			const auto op = take(u"*\u00d7\u00b7/\u00f7");
			if (op.isNull()) {
				return result;
			}
			_operation = true;
			const auto rhs = unary().value;
			if (op == u'/' || op == u'\u00f7') {
				if (rhs == 0.) {
					_valid = false;
					return {};
				}
				result.value /= rhs;
			} else {
				result.value *= rhs;
			}
			result.percent = false;
		}
	}

	Operand unary() {
		if (!_valid || _depth >= kMaxDepth) {
			_valid = false;
			return {};
		}
		++_depth;
		const auto sign = take(u"+-\u2212");
		auto result = sign.isNull() ? power() : unary();
		--_depth;
		if (!std::isfinite(result.value)) {
			_valid = false;
		}
		if (!sign.isNull() && sign != u'+') {
			result.value = -result.value;
		}
		return result;
	}

	Operand power() {
		auto value = primary();
		if (!take(u"%").isNull()) {
			_operation = true;
			return { value / 100., true };
		}
		if (!take(u"^").isNull()) {
			_operation = true;
			value = std::pow(value, unary().value);
		}
		return { value };
	}

	double group() {
		const auto result = sum();
		if (take(u")").isNull()) {
			_valid = false;
		}
		return result;
	}

	double primary() {
		if (!take(u"(").isNull()) {
			return group();
		} else if (!take(u"\u221a").isNull()) {
			_operation = true;
			return std::sqrt(unary().value);
		} else if (!take(u"\u03c0").isNull()) {
			return std::numbers::pi;
		}
		auto length = 0;
		for (const auto ch : _rest) {
			if (ch < u'a' || ch > u'z') {
				break;
			}
			++length;
		}
		if (length) {
			const auto name = _rest.left(length);
			_rest = _rest.sliced(length);
			return named(name);
		}
		for (const auto ch : _rest) {
			if ((ch < u'0' || ch > u'9') && ch != u'.' && ch != u',') {
				break;
			}
			++length;
		}
		auto number = _rest.left(length).toString();
		_rest = _rest.sliced(length);
		auto ok = false;
		const auto value = number.replace(u',', u'.').toDouble(&ok);
		if (!ok) {
			_valid = false;
		}
		return value;
	}

	double named(QStringView name) {
		if (name == u"pi") {
			return std::numbers::pi;
		} else if (name == u"e") {
			return std::numbers::e;
		} else if (take(u"(").isNull()) {
			_valid = false;
			return 0.;
		}
		_operation = true;
		const auto x = group();
		if (name == u"sqrt") return std::sqrt(x);
		if (name == u"abs") return std::abs(x);
		if (name == u"ln") return std::log(x);
		if (name == u"log") return std::log10(x);
		if (name == u"sin") return std::sin(x);
		if (name == u"cos") return std::cos(x);
		if (name == u"tan") return std::tan(x);
		if (name == u"round") return std::round(x);
		if (name == u"floor") return std::floor(x);
		if (name == u"ceil") return std::ceil(x);
		_valid = false;
		return 0.;
	}

	QStringView _rest;
	int _depth = 0;
	bool _operation = false;
	bool _valid = true;
};

QString FormatResult(double value) {
	if (value == 0.) {
		return u"0"_q;
	}
	const auto magnitude = std::abs(value);
	auto digits = QString::number(magnitude, 'e', 11);
	const auto e = digits.indexOf(u'e');
	const auto exponent = digits.mid(e + 1).toInt();
	digits.truncate(e);
	digits.remove(u'.');
	while (digits.endsWith(u'0')) {
		digits.chop(1);
	}
	if (magnitude >= 1e15 || magnitude < 1e-9) {
		if (digits.size() > 1) {
			digits.insert(1, u'.');
		}
		digits += (exponent < 0) ? u"E"_q : u"E+"_q;
		digits += QString::number(exponent);
	} else if (exponent < 0) {
		digits.prepend(u"0."_q + QString(-1 - exponent, u'0'));
	} else if (exponent + 1 < digits.size()) {
		digits.insert(exponent + 1, u'.');
	} else {
		digits.append(QString(exponent + 1 - digits.size(), u'0'));
	}
	return (value < 0.) ? (u"-"_q + digits) : digits;
}

} // namespace

bool ApplyCalculator(TextWithTags &draft, int maxLength) {
	if (draft.text.isEmpty() || !draft.tags.isEmpty()
		|| !Config::MessageCalculator.current()) {
		return false;
	}
	const auto text = QStringView(draft.text).trimmed();
	if (text.size() > kMaxLength || !text.startsWith(u'=')) {
		return false;
	}
	const auto expression = text.sliced(1).trimmed();
	const auto result = Parser(expression).evaluate();
	if (!result) {
		return false;
	}
	const auto output = expression.toString() + u" = "_q + FormatResult(*result);
	if (output.size() <= maxLength) {
		draft.text = output;
	}
	return true;
}

} // namespace Entiny::Chats

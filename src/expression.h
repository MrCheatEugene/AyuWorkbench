void Require(bool condition, const char *what) {
    if (!condition) throw std::invalid_argument(what);
}

std::wstring Trim(std::wstring_view value) {
    const auto a = value.find_first_not_of(L" \t\r\n");
    if (a == value.npos) return {};
    return std::wstring(value.substr(a, value.find_last_not_of(L" \t\r\n") - a + 1));
}

double ParseNumber(const std::wstring &token) {
    std::wistringstream in(token);
    in.imbue(std::locale::classic());
    double result = 0;
    in >> result;
    Require(!in.fail() && in.peek() == WEOF && std::isfinite(result), "Use finite numbers.");
    return result;
}

class Expression {
public:
    explicit Expression(std::wstring_view text) : _text(text) {
        Require(text.size() <= 150, "Expression is too long.");
    }
    double evaluate() {
        const auto result = sum(0);
        Require(peek() == 0, "Use numbers, parentheses and + - * / % **.");
        return result;
    }
private:
    wchar_t peek() {
        while (_at < _text.size() && std::iswspace(_text[_at])) ++_at;
        return _at < _text.size() ? _text[_at] : 0;
    }
    double sum(int depth) {
        auto v = term(depth);
        for (auto op = peek(); op == '+' || op == '-'; op = peek()) {
            ++_at;
            auto next = term(depth);
            v = op == '+' ? v + next : v - next;
        }
        return v;
    }
    double term(int depth) {
        auto v = unary(depth);
        for (auto op = peek(); op == '*' || op == '/' || op == '%'; op = peek()) {
            ++_at;
            const auto floorDiv=op=='/' && peek()=='/';
            if(floorDiv)++_at;
            const auto next = unary(depth);
            if (op == '*') v *= next;
            else {
                Require(next != 0, "Division by zero.");
                v = op == '%' ? v - std::floor(v / next) * next : (floorDiv? std::floor(v / next) : v / next);
            }
        }
        return v;
    }
    double unary(int depth) {
        Require(depth < 40, "Expression has too many nested levels.");
        const auto op = peek();
        if (op == '+' || op == '-') {
            ++_at;
            return (op == '-' ? -1 : 1) * unary(depth + 1);
        }
        auto v = primary(depth);
        if (peek() == '*' && _at + 1 < _text.size() && _text[_at + 1] == '*') {
            _at += 2;
            auto exponent = unary(depth + 1);
            Require(std::abs(exponent) <= 100, "Exponent is outside the supported range.");
            v = std::pow(v, exponent);
        }
        return v;
    }
    double primary(int depth) {
        if (peek() == '(') {
            ++_at;
            auto v = sum(depth + 1);
            Require(peek() == ')', "Expected a closing parenthesis.");
            ++_at;
            return v;
        }
        const auto start = _at;
        while (_at < _text.size() && (std::iswdigit(_text[_at]) || _text[_at] == '.')) ++_at;
        Require(_at > start, "Expected a number.");
        return ParseNumber(std::wstring(_text.substr(start, _at - start)));
    }
    std::wstring_view _text;
    size_t _at = 0;
};


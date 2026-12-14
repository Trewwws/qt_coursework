#include "core/Json.hpp"

#include "core/TextUtils.hpp"

#include <cctype>
#include <cstdio>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace phonebook::core {

namespace {

constexpr int kMaxJsonDepth = 256;

class JsonParser {
public:
    explicit JsonParser(const std::string& input) : input_(input) {}

    JsonValue parseRoot() {
        skipWhitespace();
        JsonValue root = parseValue(0);
        skipWhitespace();
        if (pos_ != input_.size()) {
            throw std::runtime_error(errorMessage("unexpected trailing characters"));
        }
        return root;
    }

private:
    const std::string& input_;
    std::size_t pos_ = 0;

    void skipWhitespace() {
        while (pos_ < input_.size()) {
            const char ch = input_[pos_];
            if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
                ++pos_;
            } else {
                break;
            }
        }
    }

    std::string errorMessage(const std::string& msg) const {
        return "JSON parse error at offset " + std::to_string(pos_) + ": " + msg;
    }

    char peek() const {
        if (pos_ >= input_.size()) {
            throw std::runtime_error(errorMessage("unexpected end of input"));
        }
        return input_[pos_];
    }

    char take() {
        const char ch = peek();
        ++pos_;
        return ch;
    }

    JsonValue parseValue(int depth) {
        if (depth > kMaxJsonDepth) {
            throw std::runtime_error(errorMessage("maximum nesting depth exceeded"));
        }

        skipWhitespace();
        const char ch = peek();
        switch (ch) {
        case 'n':
            return parseNull();
        case 't':
        case 'f':
            return parseBool();
        case '"':
            return JsonValue(parseString());
        case '[':
            return parseArray(depth + 1);
        case '{':
            return parseObject(depth + 1);
        default:
            if (ch == '-' || (ch >= '0' && ch <= '9')) {
                return parseNumber();
            }
            throw std::runtime_error(errorMessage("unexpected token"));
        }
    }

    JsonValue parseNull() {
        if (input_.compare(pos_, 4, "null") != 0) {
            throw std::runtime_error(errorMessage("expected 'null'"));
        }
        pos_ += 4;
        return JsonValue(nullptr);
    }

    JsonValue parseBool() {
        if (input_.compare(pos_, 4, "true") == 0) {
            pos_ += 4;
            return JsonValue(true);
        }
        if (input_.compare(pos_, 5, "false") == 0) {
            pos_ += 5;
            return JsonValue(false);
        }
        throw std::runtime_error(errorMessage("expected boolean literal"));
    }

    unsigned int parseHex4() {
        if (pos_ + 4 > input_.size()) {
            throw std::runtime_error(errorMessage("incomplete unicode escape"));
        }
        unsigned int value = 0;
        for (int i = 0; i < 4; ++i) {
            const char ch = input_[pos_++];
            value <<= 4;
            if (ch >= '0' && ch <= '9') {
                value |= static_cast<unsigned int>(ch - '0');
            } else if (ch >= 'a' && ch <= 'f') {
                value |= static_cast<unsigned int>(10 + ch - 'a');
            } else if (ch >= 'A' && ch <= 'F') {
                value |= static_cast<unsigned int>(10 + ch - 'A');
            } else {
                throw std::runtime_error(errorMessage("invalid hex digit in unicode escape"));
            }
        }
        return value;
    }

    std::string parseString() {
        if (take() != '"') {
            throw std::runtime_error(errorMessage("expected '\"'"));
        }

        std::string result;
        while (true) {
            const char ch = take();
            if (ch == '"') {
                return result;
            }
            if (static_cast<unsigned char>(ch) < 0x20) {
                throw std::runtime_error(errorMessage("unescaped control character in string"));
            }
            if (ch != '\\') {
                result.push_back(ch);
                continue;
            }

            const char esc = take();
            switch (esc) {
            case '"':
                result.push_back('"');
                break;
            case '\\':
                result.push_back('\\');
                break;
            case '/':
                result.push_back('/');
                break;
            case 'b':
                result.push_back('\b');
                break;
            case 'f':
                result.push_back('\f');
                break;
            case 'n':
                result.push_back('\n');
                break;
            case 'r':
                result.push_back('\r');
                break;
            case 't':
                result.push_back('\t');
                break;
            case 'u': {
                const unsigned int code = parseHex4();
                char32_t codePoint = code;
                if (code >= 0xD800 && code <= 0xDBFF) {
                    if (pos_ + 2 > input_.size() || input_[pos_] != '\\' || input_[pos_ + 1] != 'u') {
                        throw std::runtime_error(errorMessage("unpaired high surrogate"));
                    }
                    pos_ += 2;
                    const unsigned int low = parseHex4();
                    if (low < 0xDC00 || low > 0xDFFF) {
                        throw std::runtime_error(errorMessage("invalid low surrogate"));
                    }
                    codePoint = 0x10000 + (((code - 0xD800) << 10) | (low - 0xDC00));
                } else if (code >= 0xDC00 && code <= 0xDFFF) {
                    throw std::runtime_error(errorMessage("unexpected low surrogate"));
                }
                text::appendUtf8(codePoint, result);
                break;
            }
            default:
                throw std::runtime_error(errorMessage("invalid escape sequence"));
            }
        }
    }

    JsonValue parseNumber() {
        const std::size_t start = pos_;
        if (input_[pos_] == '-') {
            ++pos_;
        }
        if (pos_ >= input_.size() || !std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
            throw std::runtime_error(errorMessage("invalid number"));
        }
        if (input_[pos_] == '0') {
            ++pos_;
        } else {
            while (pos_ < input_.size() && std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
                ++pos_;
            }
        }

        bool isFloat = false;
        if (pos_ < input_.size() && input_[pos_] == '.') {
            isFloat = true;
            ++pos_;
            if (pos_ >= input_.size() || !std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
                throw std::runtime_error(errorMessage("invalid fractional number"));
            }
            while (pos_ < input_.size() && std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
                ++pos_;
            }
        }

        if (pos_ < input_.size() && (input_[pos_] == 'e' || input_[pos_] == 'E')) {
            isFloat = true;
            ++pos_;
            if (pos_ < input_.size() && (input_[pos_] == '+' || input_[pos_] == '-')) {
                ++pos_;
            }
            if (pos_ >= input_.size() || !std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
                throw std::runtime_error(errorMessage("invalid exponent in number"));
            }
            while (pos_ < input_.size() && std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
                ++pos_;
            }
        }

        const std::string token = input_.substr(start, pos_ - start);
        if (!isFloat) {
            try {
                std::size_t parsedLen = 0;
                const long long val = std::stoll(token, &parsedLen, 10);
                if (parsedLen == token.size()) {
                    return JsonValue(static_cast<std::int64_t>(val));
                }
            } catch (const std::out_of_range&) {
            }
        }

        try {
            std::size_t parsedLen = 0;
            const double val = std::stod(token, &parsedLen);
            if (parsedLen != token.size()) {
                throw std::runtime_error(errorMessage("invalid number format"));
            }
            return JsonValue(val);
        } catch (const std::exception&) {
            throw std::runtime_error(errorMessage("number out of range"));
        }
    }

    JsonValue parseArray(int depth) {
        take();
        JsonValue::Array arr;
        skipWhitespace();
        if (peek() == ']') {
            take();
            return JsonValue(std::move(arr));
        }

        while (true) {
            arr.push_back(parseValue(depth));
            skipWhitespace();
            const char sep = take();
            if (sep == ']') {
                return JsonValue(std::move(arr));
            }
            if (sep != ',') {
                throw std::runtime_error(errorMessage("expected ',' or ']' in array"));
            }
        }
    }

    JsonValue parseObject(int depth) {
        take();
        JsonValue::Object obj;
        skipWhitespace();
        if (peek() == '}') {
            take();
            return JsonValue(std::move(obj));
        }

        while (true) {
            skipWhitespace();
            std::string key = parseString();
            skipWhitespace();
            if (take() != ':') {
                throw std::runtime_error(errorMessage("expected ':' after object key"));
            }
            obj[std::move(key)] = parseValue(depth);
            skipWhitespace();
            const char sep = take();
            if (sep == '}') {
                return JsonValue(std::move(obj));
            }
            if (sep != ',') {
                throw std::runtime_error(errorMessage("expected ',' or '}' in object"));
            }
        }
    }
};

void escapeStringTo(const std::string& str, std::string& out) {
    out.push_back('"');
    for (unsigned char ch : str) {
        switch (ch) {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\b':
            out += "\\b";
            break;
        case '\f':
            out += "\\f";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        case '\t':
            out += "\\t";
            break;
        default:
            if (ch < 0x20) {
                char buf[7];
                std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(ch));
                out += buf;
            } else {
                out.push_back(static_cast<char>(ch));
            }
            break;
        }
    }
    out.push_back('"');
}

void dumpTo(const JsonValue& val, int indent, int level, std::string& out) {
    if (val.isNull()) {
        out += "null";
    } else if (val.isBool()) {
        out += (val.asBool() ? "true" : "false");
    } else if (val.isInt64()) {
        out += std::to_string(val.asInt64());
    } else if (val.isNumber()) {
        std::ostringstream oss;
        oss << val.asDouble();
        out += oss.str();
    } else if (val.isString()) {
        escapeStringTo(val.asString(), out);
    } else if (val.isArray()) {
        const auto& arr = val.asArray();
        if (arr.empty()) {
            out += "[]";
            return;
        }
        out.push_back('[');
        if (indent > 0) {
            out.push_back('\n');
        }
        for (std::size_t i = 0; i < arr.size(); ++i) {
            if (indent > 0) {
                out.append(static_cast<std::size_t>((level + 1) * indent), ' ');
            }
            dumpTo(arr[i], indent, level + 1, out);
            if (i + 1 < arr.size()) {
                out.push_back(',');
            }
            if (indent > 0) {
                out.push_back('\n');
            }
        }
        if (indent > 0) {
            out.append(static_cast<std::size_t>(level * indent), ' ');
        }
        out.push_back(']');
    } else if (val.isObject()) {
        const auto& obj = val.asObject();
        if (obj.empty()) {
            out += "{}";
            return;
        }
        out.push_back('{');
        if (indent > 0) {
            out.push_back('\n');
        }
        std::size_t index = 0;
        for (const auto& [key, child] : obj) {
            if (indent > 0) {
                out.append(static_cast<std::size_t>((level + 1) * indent), ' ');
            }
            escapeStringTo(key, out);
            out += (indent > 0 ? ": " : ":");
            dumpTo(child, indent, level + 1, out);
            if (++index < obj.size()) {
                out.push_back(',');
            }
            if (indent > 0) {
                out.push_back('\n');
            }
        }
        if (indent > 0) {
            out.append(static_cast<std::size_t>(level * indent), ' ');
        }
        out.push_back('}');
    }
}

}

JsonValue::JsonValue(std::nullptr_t) : value_(nullptr) {}
JsonValue::JsonValue(bool value) : value_(value) {}
JsonValue::JsonValue(int value) : value_(static_cast<std::int64_t>(value)) {}
JsonValue::JsonValue(std::int64_t value) : value_(value) {}
JsonValue::JsonValue(std::uint64_t value) {
    if (value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
        throw std::overflow_error("uint64 value exceeds int64 JSON integer range");
    }
    value_ = static_cast<std::int64_t>(value);
}
JsonValue::JsonValue(double value) : value_(value) {}
JsonValue::JsonValue(const char* value) : value_(std::string(value != nullptr ? value : "")) {}
JsonValue::JsonValue(std::string value) : value_(std::move(value)) {}
JsonValue::JsonValue(Array value) : value_(std::move(value)) {}
JsonValue::JsonValue(Object value) : value_(std::move(value)) {}

bool JsonValue::isNull() const { return std::holds_alternative<std::nullptr_t>(value_); }
bool JsonValue::isBool() const { return std::holds_alternative<bool>(value_); }
bool JsonValue::isInt64() const { return std::holds_alternative<std::int64_t>(value_); }
bool JsonValue::isNumber() const {
    return std::holds_alternative<std::int64_t>(value_) || std::holds_alternative<double>(value_);
}
bool JsonValue::isString() const { return std::holds_alternative<std::string>(value_); }
bool JsonValue::isArray() const { return std::holds_alternative<Array>(value_); }
bool JsonValue::isObject() const { return std::holds_alternative<Object>(value_); }

bool JsonValue::asBool() const {
    if (!isBool()) {
        throw std::runtime_error("JSON value is not a boolean");
    }
    return std::get<bool>(value_);
}

std::int64_t JsonValue::asInt64() const {
    if (!isInt64()) {
        throw std::runtime_error("JSON value is not an integer");
    }
    return std::get<std::int64_t>(value_);
}

double JsonValue::asDouble() const {
    if (isInt64()) {
        return static_cast<double>(std::get<std::int64_t>(value_));
    }
    if (std::holds_alternative<double>(value_)) {
        return std::get<double>(value_);
    }
    throw std::runtime_error("JSON value is not a number");
}

const std::string& JsonValue::asString() const {
    if (!isString()) {
        throw std::runtime_error("JSON value is not a string");
    }
    return std::get<std::string>(value_);
}

const JsonValue::Array& JsonValue::asArray() const {
    if (!isArray()) {
        throw std::runtime_error("JSON value is not an array");
    }
    return std::get<Array>(value_);
}

JsonValue::Array& JsonValue::asArray() {
    if (!isArray()) {
        throw std::runtime_error("JSON value is not an array");
    }
    return std::get<Array>(value_);
}

const JsonValue::Object& JsonValue::asObject() const {
    if (!isObject()) {
        throw std::runtime_error("JSON value is not an object");
    }
    return std::get<Object>(value_);
}

JsonValue::Object& JsonValue::asObject() {
    if (!isObject()) {
        throw std::runtime_error("JSON value is not an object");
    }
    return std::get<Object>(value_);
}

const JsonValue* JsonValue::find(const std::string& key) const {
    if (!isObject()) {
        return nullptr;
    }
    const auto& obj = std::get<Object>(value_);
    const auto it = obj.find(key);
    return it == obj.end() ? nullptr : &it->second;
}

JsonValue JsonValue::parse(const std::string& input) {
    JsonParser parser(input);
    return parser.parseRoot();
}

std::string JsonValue::dump(int indent) const {
    std::string out;
    dumpTo(*this, indent, 0, out);
    return out;
}

}

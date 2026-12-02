#ifndef JSON_UTIL_H
#define JSON_UTIL_H

// Small JSON helpers (Person 3): build JSON text and parse flat request bodies.
// No external library needed, so the logic can be unit tested without Crow.

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

namespace json {

inline std::string escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 2);
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

inline std::string quote(const std::string& s) { return "\"" + escape(s) + "\""; }

inline std::string number(double v, int decimals = 2) {
    if (!std::isfinite(v)) return "null";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", decimals, v);
    return buf;
}

class Object {
public:
    Object& str(const std::string& k, const std::string& v) { key(k); body_ += quote(v); return *this; }
    Object& num(const std::string& k, double v, int decimals = 2) { key(k); body_ += number(v, decimals); return *this; }
    Object& integer(const std::string& k, long long v) { key(k); body_ += std::to_string(v); return *this; }
    Object& boolean(const std::string& k, bool v) { key(k); body_ += v ? "true" : "false"; return *this; }
    Object& raw(const std::string& k, const std::string& json) { key(k); body_ += json; return *this; }
    std::string dump() const { return "{" + body_ + "}"; }

private:
    void key(const std::string& k) {
        if (!body_.empty()) body_ += ',';
        body_ += quote(k) + ":";
    }
    std::string body_;
};

class Array {
public:
    Array& raw(const std::string& json) { if (!body_.empty()) body_ += ','; body_ += json; return *this; }
    Array& add(const Object& o) { return raw(o.dump()); }
    Array& str(const std::string& v) { return raw(quote(v)); }
    std::string dump() const { return "[" + body_ + "]"; }

private:
    std::string body_;
};

// ---------------------------------------------------------------- parsing ----

namespace detail {

inline bool hex4(const std::string& t, std::size_t pos, unsigned& out) {
    if (pos + 4 > t.size()) return false;
    out = 0;
    for (std::size_t i = pos; i < pos + 4; ++i) {
        char c = t[i];
        out <<= 4;
        if (c >= '0' && c <= '9') out |= static_cast<unsigned>(c - '0');
        else if (c >= 'a' && c <= 'f') out |= static_cast<unsigned>(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') out |= static_cast<unsigned>(c - 'A' + 10);
        else return false;
    }
    return true;
}

inline void appendUtf8(std::string& out, unsigned cp) {
    if (cp < 0x80) {
        out += static_cast<char>(cp);
    } else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
}

inline bool readString(const std::string& t, std::size_t& i, std::string& out, std::string& err) {
    if (i >= t.size() || t[i] != '"') {
        err = "Expected a string in JSON";
        return false;
    }
    ++i;
    out.clear();
    while (i < t.size()) {
        char c = t[i++];
        if (c == '"') return true;
        if (c == '\\') {
            if (i >= t.size()) break;
            char e = t[i++];
            switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    unsigned cp = 0;
                    if (!hex4(t, i, cp)) {
                        err = "Bad \\u escape in JSON string";
                        return false;
                    }
                    i += 4;
                    if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < t.size() && t[i] == '\\' &&
                        t[i + 1] == 'u') {
                        unsigned lo = 0;
                        if (hex4(t, i + 2, lo) && lo >= 0xDC00 && lo <= 0xDFFF) {
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                            i += 6;
                        }
                    }
                    appendUtf8(out, cp);
                    break;
                }
                default:
                    err = "Bad escape in JSON string";
                    return false;
            }
        } else if (static_cast<unsigned char>(c) < 0x20) {
            err = "Control character inside JSON string";
            return false;
        } else {
            out += c;
        }
    }
    err = "Unterminated string in JSON";
    return false;
}

}  // namespace detail

// Parses {"a": "text", "b": 12.5, "c": true, "d": null} into a string map.
// Numbers / booleans are stored as their text, null as "".
// Nested objects and arrays are rejected (our API never needs them).
inline bool parseFlatObject(const std::string& t, std::map<std::string, std::string>& out,
                            std::string& err) {
    out.clear();
    std::size_t i = 0;
    auto ws = [&]() {
        while (i < t.size() && std::isspace(static_cast<unsigned char>(t[i]))) ++i;
    };
    auto fail = [&](const std::string& m) {
        err = m;
        return false;
    };

    ws();
    if (i >= t.size() || t[i] != '{') return fail("Request body must be a JSON object");
    ++i;
    ws();
    if (i < t.size() && t[i] == '}') {
        ++i;
        ws();
        return i == t.size() ? true : fail("Unexpected text after JSON");
    }
    while (true) {
        ws();
        std::string key;
        if (!detail::readString(t, i, key, err)) return false;
        ws();
        if (i >= t.size() || t[i] != ':') return fail("Expected ':' in JSON");
        ++i;
        ws();
        if (i >= t.size()) return fail("Unexpected end of JSON");

        std::string value;
        if (t[i] == '"') {
            if (!detail::readString(t, i, value, err)) return false;
        } else if (t[i] == '{' || t[i] == '[') {
            return fail("Nested JSON values are not supported");
        } else {
            std::size_t s = i;
            while (i < t.size() && t[i] != ',' && t[i] != '}' &&
                   !std::isspace(static_cast<unsigned char>(t[i])))
                ++i;
            value = t.substr(s, i - s);
            if (value.empty()) return fail("Missing value in JSON");
            if (value == "null") {
                value.clear();
            } else if (value != "true" && value != "false") {
                if (value.find_first_not_of("0123456789+-.eE") != std::string::npos)
                    return fail("Invalid value in JSON");
                char* end = nullptr;
                double d = std::strtod(value.c_str(), &end);
                if (*end != '\0' || !std::isfinite(d)) return fail("Invalid number in JSON");
            }
        }
        out[key] = value;

        ws();
        if (i >= t.size()) return fail("Unexpected end of JSON");
        if (t[i] == ',') {
            ++i;
            continue;
        }
        if (t[i] == '}') {
            ++i;
            break;
        }
        return fail("Expected ',' or '}' in JSON");
    }
    ws();
    if (i != t.size()) return fail("Unexpected text after JSON");
    return true;
}

}  // namespace json

#endif

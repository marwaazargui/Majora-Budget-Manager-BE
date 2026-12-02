#include "Validation.h"

#include <cctype>
#include <cmath>
#include <cstdlib>

namespace validation {

std::string trim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

static bool allDigits(const std::string& s, std::size_t from, std::size_t len) {
    if (from + len > s.size()) return false;
    for (std::size_t i = from; i < from + len; ++i)
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    return true;
}

bool isValidMonth(const std::string& m) {
    if (m.size() != 7 || m[4] != '-' || !allDigits(m, 0, 4) || !allDigits(m, 5, 2))
        return false;
    int year = std::stoi(m.substr(0, 4));
    int month = std::stoi(m.substr(5, 2));
    return year >= 1900 && year <= 2100 && month >= 1 && month <= 12;
}

bool isValidDate(const std::string& d) {
    if (d.size() != 10 || d[7] != '-' || !isValidMonth(d.substr(0, 7)) ||
        !allDigits(d, 8, 2))
        return false;
    int year = std::stoi(d.substr(0, 4));
    int month = std::stoi(d.substr(5, 2));
    int day = std::stoi(d.substr(8, 2));
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = days[month - 1];
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    if (month == 2 && leap) maxDay = 29;
    return day >= 1 && day <= maxDay;
}

bool isValidAmount(double a) {
    return std::isfinite(a) && a > 0.0 && a <= 1000000000.0;
}

bool parseAmount(const std::string& text, double& out) {
    std::string t = trim(text);
    if (t.empty()) return false;
    char* end = nullptr;
    double v = std::strtod(t.c_str(), &end);
    if (end == t.c_str() || *end != '\0' || !std::isfinite(v)) return false;
    out = v;
    return true;
}

}  // namespace validation

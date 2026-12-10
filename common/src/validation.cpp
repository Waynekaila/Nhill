#include "nhill/validation.hpp"

#include <algorithm>
#include <array>
#include <cctype>

namespace nhill::validation {

std::string trim(std::string_view s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return std::string(s.substr(b, e - b));
}

std::string toLowerAscii(std::string_view s) {
    std::string out(s);
    for (auto& ch : out) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return out;
}

bool isValidEmail(std::string_view raw) {
    std::string e = trim(raw);
    if (e.empty() || e.size() > 254) return false;
    auto at = e.find('@');
    if (at == std::string::npos || at == 0 || at != e.rfind('@')) return false;
    std::string local = e.substr(0, at), domain = e.substr(at + 1);
    if (local.size() > 64 || domain.size() < 3) return false;
    auto dot = domain.rfind('.');
    if (dot == std::string::npos || dot == 0 || dot == domain.size() - 1) return false;
    if (domain.find("..") != std::string::npos || local.find("..") != std::string::npos) return false;
    for (char ch : e) {
        unsigned char c = static_cast<unsigned char>(ch);
        if (c <= 0x20 || c == 0x7F || ch == ',' || ch == ';' || ch == '<' || ch == '>' || ch == '"' ||
            ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '\\')
            return false;
    }
    return true;
}

std::string normalizeEmail(std::string_view email) { return toLowerAscii(trim(email)); }

std::optional<std::string> normalizePhone(std::string_view phone) {
    std::string out;
    std::string t = trim(phone);
    for (size_t i = 0; i < t.size(); ++i) {
        char ch = t[i];
        if (ch == '+' && out.empty()) {
            out.push_back('+');
        } else if (ch >= '0' && ch <= '9') {
            out.push_back(ch);
        } else if (ch == ' ' || ch == '-' || ch == '.' || ch == '(' || ch == ')') {
            continue;
        } else {
            return std::nullopt;
        }
    }
    size_t digits = static_cast<size_t>(std::count_if(out.begin(), out.end(), [](char c) { return c >= '0' && c <= '9'; }));
    if (digits < 8 || digits > 15) return std::nullopt;
    return out;
}

std::optional<std::string> normalizeLegalId(std::string_view id) {
    std::string out;
    for (char ch : id) {
        unsigned char c = static_cast<unsigned char>(ch);
        if (ch == ' ' || ch == '.' || ch == '-' || ch == '/' || ch == '_' || ch == '\t') continue;
        if (c < 0x20 || c == 0x7F) return std::nullopt;
        out.push_back(static_cast<char>(std::toupper(c)));
    }
    if (out.empty() || out.size() > 64) return std::nullopt;
    return out;
}

PasswordIssue checkPassword(std::string_view password, std::string_view email) {
    auto len = utf8Length(password);
    if (!len || *len < kMinPasswordLength) return PasswordIssue::TooShort;
    if (password.size() > kMaxPasswordBytes) return PasswordIssue::TooLong;
    if (!email.empty() && toLowerAscii(password) == normalizeEmail(email)) return PasswordIssue::SameAsEmail;
    // Very common choices of 8 characters or more (whole-password comparison, lower case).
    // Since 2.0.0 the minimum is 8 characters, so 8- and 9-character favourites are listed too.
    static constexpr std::array<std::string_view, 40> kCommon{
        "1234567890", "0123456789", "motdepasse", "motdepasse1", "password12", "password123",
        "azertyuiop", "qwertyuiop", "1111111111", "abcdefghij", "nhill1", "nhill123",
        "12345678", "123456789", "87654321", "98765432", "password", "password1", "passw0rd",
        "azerty12", "azerty123", "qwerty12", "qwerty123", "azertyui", "qwertyui", "abcd1234",
        "abc12345", "1q2w3e4r", "1qaz2wsx", "iloveyou", "sunshine", "football", "baseball",
        "bienvenue", "welcome1", "jetaime1", "nhill2026", "nhill123456", "kinshasa", "congo123"};
    std::string lower = toLowerAscii(password);
    for (auto c : kCommon)
        if (lower == c) return PasswordIssue::TooCommon;
    // Repetition of one code point (UTF-8 aware): "aaaaaaaaaa", "éééééééééé".
    unsigned char c0 = static_cast<unsigned char>(password[0]);
    size_t n = c0 < 0x80 ? 1 : (c0 >> 5) == 0x6 ? 2 : (c0 >> 4) == 0xE ? 3 : 4;
    bool repetitive = password.size() % n == 0;
    for (size_t i = n; repetitive && i < password.size(); i += n)
        repetitive = password.substr(i, n) == password.substr(0, n);
    if (repetitive) return PasswordIssue::Repetitive;
    return PasswordIssue::None;
}

const char* passwordIssueCode(PasswordIssue p) {
    switch (p) {
        case PasswordIssue::None: return "ok";
        case PasswordIssue::TooShort: return "password_too_short";
        case PasswordIssue::TooLong: return "password_too_long";
        case PasswordIssue::SameAsEmail: return "password_same_as_email";
        case PasswordIssue::TooCommon: return "password_too_common";
        case PasswordIssue::Repetitive: return "password_repetitive";
    }
    return "password_invalid";
}

bool isValidLanguage(std::string_view lang) { return lang == "fr" || lang == "en"; }

bool isValidCountryCode(std::string_view cc) {
    return cc.size() == 2 && std::isupper(static_cast<unsigned char>(cc[0])) &&
           std::isupper(static_cast<unsigned char>(cc[1]));
}

namespace {

// Length of the well-formed UTF-8 sequence starting at s[i] (RFC 3629: no overlong
// forms, no surrogates, nothing above U+10FFFF), or 0 when there is none.
size_t utf8SequenceAt(std::string_view s, size_t i) {
    const auto b = [&](size_t k) { return static_cast<unsigned char>(s[i + k]); };
    const unsigned char c = b(0);
    size_t n;
    unsigned char lo = 0x80, hi = 0xBF;  // allowed range of the second byte
    if (c < 0x80) return 1;
    if (c >= 0xC2 && c <= 0xDF) n = 2;
    else if (c >= 0xE0 && c <= 0xEF) {
        n = 3;
        if (c == 0xE0) lo = 0xA0;
        if (c == 0xED) hi = 0x9F;
    } else if (c >= 0xF0 && c <= 0xF4) {
        n = 4;
        if (c == 0xF0) lo = 0x90;
        if (c == 0xF4) hi = 0x8F;
    } else {
        return 0;
    }
    if (i + n > s.size()) return 0;
    if (b(1) < lo || b(1) > hi) return 0;
    for (size_t k = 2; k < n; ++k)
        if ((b(k) & 0xC0) != 0x80) return 0;
    return n;
}

}  // namespace

std::string utf8Truncate(std::string_view s, size_t maxBytes, std::string_view ellipsis) {
    std::string out;
    out.reserve(std::min(s.size(), maxBytes));
    // First pass: the whole text, repaired, if it fits.
    size_t i = 0;
    for (; i < s.size();) {
        size_t n = utf8SequenceAt(s, i);
        if (out.size() + (n ? n : 1) > maxBytes) break;
        if (n) out.append(s.substr(i, n));
        else out.push_back('?');
        i += n ? n : 1;
    }
    if (i == s.size() || ellipsis.empty() || ellipsis.size() > maxBytes) return out;
    // Shortened: make room for the ellipsis, removing whole characters only.
    while (!out.empty() && out.size() + ellipsis.size() > maxBytes) {
        size_t k = out.size() - 1;
        while (k > 0 && (static_cast<unsigned char>(out[k]) & 0xC0) == 0x80) --k;
        out.resize(k);
    }
    out.append(ellipsis);
    return out;
}

std::optional<size_t> utf8Length(std::string_view s) {
    size_t count = 0;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        size_t n = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 0;
        if (n == 0 || i + n > s.size()) return std::nullopt;
        for (size_t k = 1; k < n; ++k)
            if ((static_cast<unsigned char>(s[i + k]) >> 6) != 0x2) return std::nullopt;
        i += n;
        ++count;
    }
    return count;
}

bool isValidText(std::string_view s, size_t maxLen, bool allowEmpty) {
    std::string t = trim(s);
    if (t.empty()) return allowEmpty;
    auto len = utf8Length(t);
    if (!len || *len > maxLen) return false;
    for (char ch : t) {
        unsigned char c = static_cast<unsigned char>(ch);
        if ((c < 0x20 && ch != '\n') || c == 0x7F) return false;
    }
    return true;
}

}  // namespace nhill::validation

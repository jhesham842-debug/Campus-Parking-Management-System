#ifndef VALIDATION_H
#define VALIDATION_H

#include <cctype>
#include <ctime>
#include <string>
#include <vector>

// Shared input rules for the whole system (no state, header only).
// Every form (users, staff, vehicles, profile) uses these same functions and
// the same message texts, so the rules are written in ONE place.
namespace validation {

// ------------------------------------------------------------ helpers

inline bool isBlank(const std::string& text) {
    return text.find_first_not_of(" \t") == std::string::npos;
}

inline bool allDigits(const std::string& text) {
    if (text.empty()) return false;
    for (char c : text) {
        if (c < '0' || c > '9') return false;
    }
    return true;
}

inline std::string toLowerAscii(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return text;
}

// Decodes UTF-8 into code points. Returns false for malformed input.
inline bool decodeUtf8(const std::string& text, std::vector<unsigned>& out) {
    out.clear();
    size_t i = 0;
    while (i < text.size()) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        unsigned cp = 0;
        size_t extra = 0;

        if (c < 0x80)              { cp = c;        extra = 0; }
        else if ((c >> 5) == 0x06) { cp = c & 0x1F; extra = 1; }
        else if ((c >> 4) == 0x0E) { cp = c & 0x0F; extra = 2; }
        else if ((c >> 3) == 0x1E) { cp = c & 0x07; extra = 3; }
        else return false;

        for (size_t k = 1; k <= extra; ++k) {
            if (i + k >= text.size()) return false;
            unsigned char next = static_cast<unsigned char>(text[i + k]);
            if ((next >> 6) != 0x02) return false;
            cp = (cp << 6) | (next & 0x3F);
        }
        out.push_back(cp);
        i += extra + 1;
    }
    return true;
}

// English letters (A-Z, a-z) or Arabic letters (hamza ... yaa, without
// tatweel and without diacritics).
inline bool isNameLetter(unsigned cp) {
    if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z')) return true;
    if (cp >= 0x0621 && cp <= 0x063A) return true;
    if (cp >= 0x0641 && cp <= 0x064A) return true;
    return false;
}

// ------------------------------------------------------------ e-mail

// local@domain, e.g. name@campus.edu
//  - local part: letters, digits and . _ % + - (no leading/trailing/double dot)
//  - domain: dot-separated labels of letters, digits and '-' (a label cannot
//    start or end with '-'), last label = letters only, at least 2 of them.
inline bool isValidEmail(const std::string& email) {
    if (email.empty() || email.size() > 254) return false;

    size_t at = email.find('@');
    if (at == std::string::npos || at == 0) return false;
    if (email.find('@', at + 1) != std::string::npos) return false;

    std::string local = email.substr(0, at);
    std::string domain = email.substr(at + 1);

    if (local.size() > 64 || local.front() == '.' || local.back() == '.') return false;
    for (size_t i = 0; i < local.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(local[i]);
        bool ok = std::isalnum(c) || c == '.' || c == '_' || c == '%' || c == '+' || c == '-';
        if (!ok || c >= 0x80) return false;
        if (c == '.' && i + 1 < local.size() && local[i + 1] == '.') return false;
    }

    if (domain.empty() || domain.find('.') == std::string::npos) return false;

    std::vector<std::string> labels;
    size_t start = 0;
    while (true) {
        size_t dot = domain.find('.', start);
        labels.push_back(domain.substr(start, dot == std::string::npos ? std::string::npos
                                                                      : dot - start));
        if (dot == std::string::npos) break;
        start = dot + 1;
    }

    for (const std::string& label : labels) {
        if (label.empty() || label.front() == '-' || label.back() == '-') return false;
        for (char ch : label) {
            unsigned char c = static_cast<unsigned char>(ch);
            if (c >= 0x80 || !(std::isalnum(c) || c == '-')) return false;
        }
    }

    const std::string& tld = labels.back();
    if (tld.size() < 2) return false;
    for (char ch : tld) {
        if (!std::isalpha(static_cast<unsigned char>(ch))) return false;
    }
    return true;
}

// E-mails are compared without caring about upper/lower case
// (Sara@cu.edu and sara@CU.edu are the same address).
inline bool sameEmail(const std::string& a, const std::string& b) {
    return toLowerAscii(a) == toLowerAscii(b);
}

// ------------------------------------------------------------ name

// Names are compared without caring about upper/lower case or extra spaces:
// "Sara  Ali Hassan" and "sara ali hassan" are the same person.
inline std::string normalizeName(const std::string& name) {
    std::string result;
    bool pendingSpace = false;
    for (char c : name) {
        if (c == ' ' || c == '\t') {
            pendingSpace = !result.empty();
            continue;
        }
        if (pendingSpace) { result += ' '; pendingSpace = false; }
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        result += c;
    }
    return result;
}

inline bool sameName(const std::string& a, const std::string& b) {
    return normalizeName(a) == normalizeName(b);
}

// IDs and license numbers: spaces/hyphens and letter case do not matter.
inline std::string normalizeCode(const std::string& code) {
    std::string result;
    for (char c : code) {
        if (c == ' ' || c == '\t' || c == '-') continue;
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        result += c;
    }
    return result;
}

// 3 to 5 name parts separated by spaces; every part has only Arabic or
// English letters.
inline const size_t MIN_NAME_PARTS = 3;
inline const size_t MAX_NAME_PARTS = 5;

inline bool isValidFullName(const std::string& name) {
    std::vector<unsigned> chars;
    if (!decodeUtf8(name, chars)) return false;

    size_t parts = 0;
    bool inWord = false;
    for (unsigned cp : chars) {
        if (cp == ' ') {
            inWord = false;
        } else if (isNameLetter(cp)) {
            if (!inWord) ++parts;
            inWord = true;
        } else {
            return false;      // digit, symbol, tab, dot, ...
        }
    }
    return parts >= MIN_NAME_PARTS && parts <= MAX_NAME_PARTS;
}

// ------------------------------------------------------------ phone / ID

// Egyptian mobile: exactly 11 digits starting with 010, 011, 012 or 015.
inline bool isValidPhone(const std::string& phone) {
    if (phone.size() != 11 || !allDigits(phone)) return false;
    std::string prefix = phone.substr(0, 3);
    return prefix == "010" || prefix == "011" || prefix == "012" || prefix == "015";
}

// Egyptian national ID: exactly 14 digits.
inline bool isValidNationalId(const std::string& id) {
    return id.size() == 14 && allDigits(id);
}

// ------------------------------------------------------------ password

// At least 6 characters with an uppercase letter, a lowercase letter, a digit
// and a special character (any printable symbol that is not a letter/digit).
inline bool isStrongPassword(const std::string& password) {
    if (password.size() < 6) return false;

    bool upper = false, lower = false, digit = false, special = false;
    for (char ch : password) {
        unsigned char c = static_cast<unsigned char>(ch);
        if (c >= 'A' && c <= 'Z') upper = true;
        else if (c >= 'a' && c <= 'z') lower = true;
        else if (c >= '0' && c <= '9') digit = true;
        else if (c > 32 && c < 127) special = true;
    }
    return upper && lower && digit && special;
}

// ------------------------------------------------------------ vehicle

// Spaces and hyphens inside a plate are only for reading, so they are ignored
// (and English letters are compared in upper case):
// "abc 123", "ABC-123" and "ABC123" are the same plate.
inline std::string normalizePlate(const std::string& plate) {
    std::string result;
    for (char c : plate) {
        if (c == ' ' || c == '-') continue;
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        result += c;
    }
    return result;
}

// Egyptian plate as used by the system (see the vehicles in the project data,
// e.g. ABC123, XYZ789, VIS001): 1 to 3 letters (Arabic or English) followed by
// 1 to 4 digits. To support another format, change only this function.
inline bool isValidPlate(const std::string& plate) {
    std::vector<unsigned> chars;
    if (!decodeUtf8(normalizePlate(plate), chars)) return false;

    size_t letters = 0, digits = 0;
    size_t i = 0;
    while (i < chars.size() && isNameLetter(chars[i])) { ++letters; ++i; }
    while (i < chars.size() && chars[i] >= '0' && chars[i] <= '9') { ++digits; ++i; }

    if (i != chars.size()) return false;
    return letters >= 1 && letters <= 3 && digits >= 1 && digits <= 4;
}

inline bool isLeapYear(int y) {
    return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

// YYYY-MM-DD, a real calendar date, strictly after today.
inline bool isValidFutureDate(const std::string& text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') return false;
    if (!allDigits(text.substr(0, 4)) || !allDigits(text.substr(5, 2)) ||
        !allDigits(text.substr(8, 2))) {
        return false;
    }

    int year = std::stoi(text.substr(0, 4));
    int month = std::stoi(text.substr(5, 2));
    int day = std::stoi(text.substr(8, 2));

    if (month < 1 || month > 12 || day < 1) return false;
    static const int DAYS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = DAYS[month - 1] + ((month == 2 && isLeapYear(year)) ? 1 : 0);
    if (day > maxDay) return false;

    std::time_t now = std::time(nullptr);
    std::tm* today = std::localtime(&now);
    if (!today) return false;

    int t = (today->tm_year + 1900) * 10000 + (today->tm_mon + 1) * 100 + today->tm_mday;
    return year * 10000 + month * 100 + day > t;
}

// ------------------------------------------------------------ messages

inline std::string nameRule() {
    return "Full name must contain 3 to 5 names, using only Arabic or English letters and spaces.";
}
inline std::string phoneRule() {
    return "Phone number must contain exactly 11 digits and start with 010, 011, 012 or 015.";
}
inline std::string nationalIdRule() {
    return "National ID must contain exactly 14 digits.";
}
inline std::string emailRule() {
    return "Email format is invalid (example: name@campus.edu).";
}
inline std::string passwordRule() {
    return "Password must be at least 6 characters and include an uppercase letter, "
           "a lowercase letter, a digit and a special character.";
}
inline std::string plateRule() {
    return "Invalid plate number. Use 1 to 3 letters followed by 1 to 4 digits "
           "(for example: ABC 123).";
}
inline std::string nameTakenRule() {
    return "This full name is already registered to another account.";
}
inline std::string phoneTakenRule() {
    return "This phone number is already used by another account.";
}
inline std::string emailTakenRule() {
    return "This email is already registered.";
}
inline std::string passwordTakenRule() {
    return "This password is already used by another account. Choose a different password.";
}
inline std::string nationalIdTakenRule() {
    return "This national ID is already registered.";
}
inline std::string universityIdTakenRule() {
    return "This university ID is already registered.";
}
inline std::string drivingLicenseTakenRule() {
    return "This driving license number is already registered.";
}
inline std::string vehicleLicenseTakenRule() {
    return "This vehicle license number is already registered.";
}
inline std::string licenseExpiryRule() {
    return "License expiry date must be a valid future date (format: YYYY-MM-DD).";
}

} // namespace validation

#endif

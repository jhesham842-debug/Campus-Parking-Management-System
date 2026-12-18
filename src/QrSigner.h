#ifndef QRSIGNER_H
#define QRSIGNER_H

// Signed, human-readable permit QR payloads (no server, no network).
//
// The QR contains a small readable "permit card" (any phone camera shows it):
//
//   SMART CAMPUS PARKING PERMIT
//   Permit ID: P1
//   Type: REGULAR
//   Owner: Sara Ahmed
//   Plate: ABC 123
//   Vehicle: Toyota Corolla (White)
//   Zone: Z-STUDENT
//   Issued: 2026-12-17
//   Valid until: 2027-12-17 23:02 (UTC+02:00)
//   SIG=843f40e9692d135ae70d83fe84809075
//
// * SIG is HMAC-SHA256 (first 128 bits) over every line above it, using a secret
//   key that only this program knows. Changing any character, or making up a
//   card, makes the signature check fail.
// * National ID, phone, e-mail and passwords are never put in the QR.
// * The key is created once, stored in smartparking_data.json ("qrSecret") and
//   reused, so QR codes stay valid after restarting the program.
//
// Header-only on purpose (no new .cpp to add to the project file).

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <random>
#include <string>
#include <vector>

namespace qrsign {

// ------------------------------------------------------------------ SHA-256
namespace detail {

inline uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

inline std::vector<uint8_t> sha256(const std::vector<uint8_t>& message) {
    static const uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                     0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};

    std::vector<uint8_t> data(message);
    const uint64_t bitLength = static_cast<uint64_t>(message.size()) * 8ULL;
    data.push_back(0x80);
    while (data.size() % 64 != 56) data.push_back(0);
    for (int i = 7; i >= 0; --i) data.push_back(static_cast<uint8_t>(bitLength >> (i * 8)));

    for (size_t offset = 0; offset < data.size(); offset += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (uint32_t(data[offset + i * 4]) << 24) | (uint32_t(data[offset + i * 4 + 1]) << 16) |
                   (uint32_t(data[offset + i * 4 + 2]) << 8) | uint32_t(data[offset + i * 4 + 3]);
        }
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            uint32_t ch = (e & f) ^ (~e & g);
            uint32_t t1 = hh + S1 + ch + K[i] + w[i];
            uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t t2 = S0 + maj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    std::vector<uint8_t> digest(32);
    for (int i = 0; i < 8; ++i) {
        digest[i * 4] = static_cast<uint8_t>(h[i] >> 24);
        digest[i * 4 + 1] = static_cast<uint8_t>(h[i] >> 16);
        digest[i * 4 + 2] = static_cast<uint8_t>(h[i] >> 8);
        digest[i * 4 + 3] = static_cast<uint8_t>(h[i]);
    }
    return digest;
}

inline std::vector<uint8_t> toBytes(const std::string& s) {
    return std::vector<uint8_t>(s.begin(), s.end());
}

inline std::string toHex(const std::vector<uint8_t>& bytes) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    for (uint8_t b : bytes) { out += digits[b >> 4]; out += digits[b & 15]; }
    return out;
}

inline bool fromHex(const std::string& hex, std::vector<uint8_t>& out) {
    if (hex.empty() || hex.size() % 2 != 0) return false;
    out.clear();
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i < hex.size(); i += 2) {
        int hi = nibble(hex[i]), lo = nibble(hex[i + 1]);
        if (hi < 0 || lo < 0) return false;
        out.push_back(static_cast<uint8_t>(hi * 16 + lo));
    }
    return true;
}

inline std::vector<uint8_t> hmacSha256(const std::vector<uint8_t>& key, const std::vector<uint8_t>& msg) {
    std::vector<uint8_t> k(key);
    if (k.size() > 64) k = sha256(k);
    k.resize(64, 0);
    std::vector<uint8_t> inner(64), outer(64);
    for (int i = 0; i < 64; ++i) { inner[i] = k[i] ^ 0x36; outer[i] = k[i] ^ 0x5c; }
    inner.insert(inner.end(), msg.begin(), msg.end());
    std::vector<uint8_t> innerHash = sha256(inner);
    outer.insert(outer.end(), innerHash.begin(), innerHash.end());
    return sha256(outer);
}

// Compares in constant time (does not stop at the first different character).
inline bool constantTimeEqual(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (size_t i = 0; i < a.size(); ++i) diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    return diff == 0;
}

// 32 random bytes. Uses the operating system's generator when it is available
// (/dev/urandom); otherwise several entropy sources are mixed and hashed.
inline std::vector<uint8_t> randomKeyBytes() {
    std::vector<uint8_t> bytes(32);
    {
        std::ifstream urandom("/dev/urandom", std::ios::binary);
        if (urandom && urandom.read(reinterpret_cast<char*>(bytes.data()), 32) && urandom.gcount() == 32) {
            return bytes;
        }
    }
    std::vector<uint8_t> pool;
    std::random_device rd;
    for (int i = 0; i < 16; ++i) {
        uint32_t v = rd();
        for (int b = 0; b < 4; ++b) pool.push_back(static_cast<uint8_t>(v >> (b * 8)));
    }
    auto addNumber = [&pool](uint64_t v) {
        for (int b = 0; b < 8; ++b) pool.push_back(static_cast<uint8_t>(v >> (b * 8)));
    };
    addNumber(static_cast<uint64_t>(std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    addNumber(static_cast<uint64_t>(std::chrono::system_clock::now().time_since_epoch().count()));
    int local = 0;
    addNumber(static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&local)));
    addNumber(static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&pool)));
    return sha256(pool);
}

inline std::string cleanField(const std::string& value) {
    std::string out;
    for (char c : value) {
        if (c == '|' || c == '\n' || c == '\r') out += '/';
        else out += c;
    }
    return out;
}

} // namespace detail

// ---------------------------------------------------------------------- key
inline std::string& keyHexStorage() {
    static std::string key;
    return key;
}

// The secret key as hex; created the first time it is needed.
inline std::string keyHex() {
    std::string& key = keyHexStorage();
    if (key.empty()) key = detail::toHex(detail::randomKeyBytes());
    return key;
}

// Used by the storage layer to bring the saved key back. Returns false when
// the saved value is not a valid 64-hex-character key (a new one is then used).
inline bool setKeyHex(const std::string& hex) {
    std::vector<uint8_t> bytes;
    if (hex.size() != 64 || !detail::fromHex(hex, bytes)) return false;
    keyHexStorage() = hex;
    return true;
}

// --------------------------------------------------------------- payloads
inline const char* header() { return "SMART CAMPUS PARKING PERMIT"; }

inline std::string trim(const std::string& text) {
    size_t start = 0, end = text.size();
    while (start < end && std::isspace(static_cast<unsigned char>(text[start]))) ++start;
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(start, end - start);
}

// Scanners, pasting and phones may add \r, spaces or blank lines. Every line is
// trimmed, empty lines are dropped and lines are joined with a single \n.
inline std::string normalize(const std::string& text) {
    std::string out, line;
    auto flush = [&]() {
        std::string t = trim(line);
        if (!t.empty()) { if (!out.empty()) out += '\n'; out += t; }
        line.clear();
    };
    for (char c : text) {
        if (c == '\n' || c == '\r') flush();
        else line += c;
    }
    flush();
    return out;
}

inline std::vector<std::string> splitLines(const std::string& normalized) {
    std::vector<std::string> lines;
    std::string line;
    for (char c : normalized) {
        if (c == '\n') { lines.push_back(line); line.clear(); }
        else line += c;
    }
    lines.push_back(line);
    return lines;
}

// True when the text is in the current permit-card format (signature not checked).
inline bool looksSigned(const std::string& payload) {
    std::vector<std::string> lines = splitLines(normalize(payload));
    return lines.size() >= 3 && lines.front() == header() && lines.back().compare(0, 4, "SIG=") == 0;
}

inline std::string signBody(const std::string& body) {
    std::vector<uint8_t> key;
    detail::fromHex(keyHex(), key);
    std::string full = detail::toHex(detail::hmacSha256(key, detail::toBytes(body)));
    return full.substr(0, 32);   // 128 bits: strong enough, keeps the QR small
}

// "2027-12-17 23:02 (UTC+02:00)" in the computer's local time, with the offset
// written out so the reader of the QR knows which clock it is.
inline std::string formatDateTime(time_t t) {
    std::tm local{}, gm{};
#ifdef _WIN32
    localtime_s(&local, &t);
    gmtime_s(&gm, &t);
#else
    localtime_r(&t, &local);
    gmtime_r(&t, &gm);
#endif
    char buffer[40];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &local);

    gm.tm_isdst = local.tm_isdst;
    long offset = static_cast<long>(t - std::mktime(&gm));   // seconds east of UTC
    std::string zone = "UTC";
    if (offset != 0) {
        int minutes = static_cast<int>(((offset < 0 ? -offset : offset) / 60) % (24 * 60));
        char z[16];
        std::snprintf(z, sizeof(z), "%c%02d:%02d", offset < 0 ? '-' : '+', minutes / 60, minutes % 60);
        zone += z;
    }
    return std::string(buffer) + " (" + zone + ")";
}

inline std::string formatDate(time_t t) {
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    char buffer[16];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &local);
    return buffer;
}

struct PermitCard {
    std::string id, type, owner, plate, vehicle, zone;
    time_t issued = 0, expiry = 0;
};

inline std::string buildPayload(const PermitCard& card) {
    auto value = [](const std::string& v, const char* fallback) {
        std::string clean = detail::cleanField(trim(v));
        return clean.empty() ? std::string(fallback) : clean;
    };
    std::string body = std::string(header()) +
        "\nPermit ID: " + value(card.id, "-") +
        "\nType: " + value(card.type, "-") +
        "\nOwner: " + value(card.owner, "-") +
        "\nPlate: " + value(card.plate, "-") +
        "\nVehicle: " + value(card.vehicle, "-") +
        "\nZone: " + value(card.zone, "Not assigned") +
        "\nIssued: " + formatDate(card.issued) +
        "\nValid until: " + formatDateTime(card.expiry);
    return body + "\nSIG=" + signBody(body);
}

// True only if the text is a permit card whose signature matches the key.
inline bool verifyPayload(const std::string& rawPayload) {
    std::string payload = normalize(rawPayload);
    if (!looksSigned(payload)) return false;
    size_t pos = payload.rfind("\nSIG=");
    if (pos == std::string::npos) return false;
    std::string body = payload.substr(0, pos);
    std::string sig = payload.substr(pos + 5);
    if (sig.size() != 32) return false;
    std::transform(sig.begin(), sig.end(), sig.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return detail::constantTimeEqual(sig, signBody(body));
}

// Reads one field (for example "Owner") out of a card; empty if it is missing.
inline std::string field(const std::string& payload, const std::string& name) {
    const std::string key = name + ": ";
    for (const std::string& line : splitLines(normalize(payload))) {
        if (line.compare(0, key.size(), key) == 0) return line.substr(key.size());
    }
    return "";
}

} // namespace qrsign

#endif

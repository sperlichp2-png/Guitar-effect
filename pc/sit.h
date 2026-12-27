// Malý HTTP server. Používá ho okno appky (jen na tomhle počítači) i ovládání z tabletu (v domácí síti, pod kódem).
#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define closesocket ::close
#define SD_BOTH SHUT_RDWR
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

inline std::string lower(std::string s) { for (auto &c : s) c = (char) tolower((unsigned char) c); return s; }
inline bool ends(const std::string &s, const char *e) { size_t n = strlen(e); return s.size() >= n && !s.compare(s.size() - n, n, e); }

struct Conn {
    SOCKET s; std::string buf; size_t pos = 0; std::mutex wm;
    explicit Conn(SOCKET x) : s(x) { int one = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *) &one, sizeof one); timeout(30000, 15000); }
    // Windows při zavření s nepřečtenými daty odpověď zahodí, proto se zbytek nejdřív dočte
    ~Conn() {
#ifdef _WIN32
        shutdown(s, SD_SEND);
#else
        shutdown(s, SHUT_WR);
#endif
        timeout(300, 300); char b[4096]; for (int i = 0; i < 256 && recv(s, b, sizeof b, 0) > 0; i++) { } closesocket(s);
    }
    void timeout(int rx, int tx) {
#ifdef _WIN32
        DWORD a = rx, b = tx;
#else
        timeval a{rx / 1000, rx % 1000 * 1000}, b{tx / 1000, tx % 1000 * 1000};
#endif
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *) &a, sizeof a); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *) &b, sizeof b);
    }
    void end() { shutdown(s, SD_BOTH); }
    bool fill() { if (pos) { buf.erase(0, pos); pos = 0; } char b[65536]; int n = (int) recv(s, b, sizeof b, 0); if (n <= 0) return false; buf.append(b, n); return true; }
    int get() { if (pos >= buf.size() && !fill()) return -1; return (uint8_t) buf[pos++]; }
    bool line(std::string &o) { o.clear(); int c; while ((c = get()) >= 0) { if (c == '\n') { if (!o.empty() && o.back() == '\r') o.pop_back(); return true; } o += (char) c; if (o.size() > 8192) return false; } return false; }
    bool read(std::string &o, size_t n) { o.clear(); o.reserve(n); while (o.size() < n) { if (pos >= buf.size() && !fill()) return false; size_t k = std::min(n - o.size(), buf.size() - pos); o.append(buf, pos, k); pos += k; } return true; }
    bool raw(const void *d, size_t n) { const char *p = (const char *) d; while (n) { int k = (int) send(s, p, (int) std::min<size_t>(n, 1 << 20), MSG_NOSIGNAL); if (k <= 0) return false; p += k; n -= k; } return true; }
    bool raw(const std::string &t) { return raw(t.data(), t.size()); }
    bool reply(const char *st, const std::string &type, const std::string &more, const std::string &body, bool keep) {
        return raw(std::string("HTTP/1.1 ") + st + "\r\nContent-Type: " + type + "\r\nContent-Length: " + std::to_string(body.size()) + "\r\nX-Content-Type-Options: nosniff\r\n" + more + "Connection: " + (keep ? "keep-alive" : "close") + "\r\n\r\n") && raw(body);
    }
};

struct Req {
    std::string method, path; std::map<std::string, std::string> h, q;
    std::string head(const char *k) const { auto i = h.find(k); return i == h.end() ? "" : i->second; }
    std::string arg(const char *k) const { auto i = q.find(k); return i == q.end() ? "" : i->second; }
    static std::string unesc(const std::string &s) { std::string o; for (size_t i = 0; i < s.size(); i++) if (s[i] == '%' && i + 2 < s.size() && isxdigit((uint8_t) s[i + 1]) && isxdigit((uint8_t) s[i + 2])) { o += (char) std::stoi(s.substr(i + 1, 2), nullptr, 16); i += 2; } else o += s[i]; return o; }
    bool read(Conn &c) {
        h.clear(); q.clear(); std::string l; if (!c.line(l)) return false; size_t a = l.find(' '), b = l.rfind(' '); if (a == std::string::npos || b <= a) return false; method = l.substr(0, a); std::string u = l.substr(a + 1, b - a - 1); size_t m = u.find('?'); path = unesc(u.substr(0, m));
        if (m != std::string::npos) { std::string s = u.substr(m + 1); size_t p = 0; while (p <= s.size()) { size_t e = std::min(s.find('&', p), s.size()); std::string x = s.substr(p, e - p); size_t k = x.find('='); if (k != std::string::npos) q[x.substr(0, k)] = unesc(x.substr(k + 1)); p = e + 1; } }
        while (c.line(l)) { if (l.empty()) return true; size_t i = l.find(':'); if (i != std::string::npos && h.size() < 60) { size_t v = l.find_first_not_of(' ', i + 1); h[lower(l.substr(0, i))] = v == std::string::npos ? "" : l.substr(v); } } return false;
    }
    bool keep() const { return lower(head("connection")) != "close"; }
};

inline const char *mime(const std::string &n) {
    static const std::map<std::string, const char *> t = {{"html", "text/html; charset=utf-8"}, {"js", "text/javascript; charset=utf-8"}, {"css", "text/css; charset=utf-8"}, {"json", "application/json; charset=utf-8"}, {"webp", "image/webp"}, {"png", "image/png"}, {"woff2", "font/woff2"}, {"webm", "video/webm"}, {"mp4", "video/mp4"}, {"ttf", "font/ttf"}};
    size_t d = n.rfind('.'); auto i = t.find(d == std::string::npos ? "" : n.substr(d + 1)); return i == t.end() ? nullptr : i->second;
}
/** Jméno souboru appky: nejvýš jedna podsložka, žádné tečky navíc. */
inline bool plain(const std::string &n) { int sl = 0, dots = 0; if (n.empty() || n.size() > 100) return false; for (size_t i = 0; i < n.size(); i++) { char c = n[i]; if (c == '/') { if (!i || ++sl > 1 || dots) return false; } else if (c == '.') { if (!i || n[i - 1] == '/' || ++dots > 1) return false; } else if (!(islower((uint8_t) c) || isdigit((uint8_t) c) || c == '_' || c == '-')) return false; } return dots == 1; }

/** Naslouchá a každé spojení obslouží ve vlastním vlákně. */
struct Listener {
    std::atomic<SOCKET> s{INVALID_SOCKET}; int port = 0; std::shared_ptr<std::atomic<int>> live = std::make_shared<std::atomic<int>>(0);
    bool open(int first, int count, bool local, std::function<void(Conn &)> f, std::function<bool(const sockaddr_in &)> may = nullptr) {
        for (int p = first; p < first + count; p++) {
            SOCKET x = socket(AF_INET, SOCK_STREAM, 0); if (x == INVALID_SOCKET) return false; sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons((uint16_t) p); a.sin_addr.s_addr = htonl(local ? INADDR_LOOPBACK : INADDR_ANY); int one = 1;
#ifdef _WIN32
            setsockopt(x, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *) &one, sizeof one);
#else
            setsockopt(x, SOL_SOCKET, SO_REUSEADDR, (const char *) &one, sizeof one);
#endif
            if (bind(x, (sockaddr *) &a, sizeof a) || listen(x, 32)) { closesocket(x); continue; }
            s = x; port = p; std::thread([x, f, may, n = live] { while (true) { sockaddr_in a{}; socklen_t l = sizeof a; SOCKET c = accept(x, (sockaddr *) &a, &l); if (c == INVALID_SOCKET) return; if ((may && !may(a)) || *n > 40) { closesocket(c); continue; } ++*n; std::thread([c, f, n] { { Conn k(c); try { f(k); } catch (...) { } } --*n; }).detach(); } }).detach(); return true;
        }
        return false;
    }
    bool running() const { return s != INVALID_SOCKET; }
    void close() { SOCKET x = s.exchange(INVALID_SOCKET); if (x != INVALID_SOCKET) { shutdown(x, SD_BOTH); closesocket(x); } port = 0; }
};

inline std::string b64(const uint8_t *b, size_t n, bool url = false) { const char *t = url ? "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_" : "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string s; for (size_t i = 0; i < n; i += 3) { uint32_t v = b[i] << 16 | (i + 1 < n ? b[i + 1] << 8 : 0) | (i + 2 < n ? b[i + 2] : 0); s += t[v >> 18]; s += t[v >> 12 & 63]; if (i + 1 < n) s += t[v >> 6 & 63]; else if (!url) s += '='; if (i + 2 < n) s += t[v & 63]; else if (!url) s += '='; } return s; }
inline std::string sha1(const std::string &m) {
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0}; std::string d = m; d += (char) 0x80; while (d.size() % 64 != 56) d += (char) 0; uint64_t n = m.size() * 8; for (int i = 7; i >= 0; i--) d += (char) (n >> (8 * i)); auto r = [](uint32_t x, int k) { return x << k | x >> (32 - k); };
    for (size_t p = 0; p < d.size(); p += 64) { uint32_t w[80]; for (int i = 0; i < 16; i++) w[i] = (uint32_t) (uint8_t) d[p + 4 * i] << 24 | (uint32_t) (uint8_t) d[p + 4 * i + 1] << 16 | (uint32_t) (uint8_t) d[p + 4 * i + 2] << 8 | (uint8_t) d[p + 4 * i + 3]; for (int i = 16; i < 80; i++) w[i] = r(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1); uint32_t a = h[0], b = h[1], c = h[2], e = h[3], f = h[4]; for (int i = 0; i < 80; i++) { uint32_t g, k; if (i < 20) { g = (b & c) | (~b & e); k = 0x5A827999; } else if (i < 40) { g = b ^ c ^ e; k = 0x6ED9EBA1; } else if (i < 60) { g = (b & c) | (b & e) | (c & e); k = 0x8F1BBCDC; } else { g = b ^ c ^ e; k = 0xCA62C1D6; } uint32_t t = r(a, 5) + g + f + k + w[i]; f = e; e = c; c = r(b, 30); b = a; a = t; } h[0] += a; h[1] += b; h[2] += c; h[3] += e; h[4] += f; }
    std::string o; for (uint32_t x : h) for (int i = 3; i >= 0; i--) o += (char) (x >> (8 * i)); return o;
}
inline std::string sha256(const std::string &m) {
    static const uint32_t K[64] = {0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}; auto r = [](uint32_t x, int k) { return x >> k | x << (32 - k); };
    auto blk = [&](const uint8_t *d) { uint32_t w[64]; for (int i = 0; i < 16; i++) w[i] = (uint32_t) d[4 * i] << 24 | (uint32_t) d[4 * i + 1] << 16 | (uint32_t) d[4 * i + 2] << 8 | d[4 * i + 3]; for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (r(w[i - 15], 7) ^ r(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (r(w[i - 2], 17) ^ r(w[i - 2], 19) ^ w[i - 2] >> 10); uint32_t s[8]; memcpy(s, h, 32); for (int i = 0; i < 64; i++) { uint32_t a = s[7] + (r(s[4], 6) ^ r(s[4], 11) ^ r(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) + K[i] + w[i], b = (r(s[0], 2) ^ r(s[0], 13) ^ r(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2])); for (int k = 7; k > 0; k--) s[k] = s[k - 1]; s[4] += a; s[0] = a + b; } for (int i = 0; i < 8; i++) h[i] += s[i]; };
    size_t p = 0; for (; p + 64 <= m.size(); p += 64) blk((const uint8_t *) m.data() + p); std::string t = m.substr(p); t += (char) 0x80; while (t.size() % 64 != 56) t += (char) 0; uint64_t n = (uint64_t) m.size() * 8; for (int i = 7; i >= 0; i--) t += (char) (n >> (8 * i)); for (size_t q = 0; q < t.size(); q += 64) blk((const uint8_t *) t.data() + q);
    std::string o; for (uint32_t x : h) for (int i = 3; i >= 0; i--) o += (char) (x >> (8 * i)); return o;
}
inline std::string hex(const std::string &b) { std::string o; for (uint8_t c : b) { o += "0123456789abcdef"[c >> 4]; o += "0123456789abcdef"[c & 15]; } return o; }
inline bool secretEq(const std::string &a, const std::string &b) { if (a.size() != b.size()) return false; int d = 0; for (size_t i = 0; i < a.size(); i++) d |= a[i] ^ b[i]; return !d; }

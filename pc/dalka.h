// Ovládání z tabletu nebo telefonu v domácí síti, stejné jako v Dalka.java. Bez šestimístného kódu nevydá nic.
// Soubory uživatele ani přihlašovací údaje se přes něj dostat nedají, posílá jen soubory appky a to, co mu dá stránka.
#pragma once
#include "sit.h"
#include <random>

class Dalka {
    static constexpr size_t MAX = 4 << 20, CLIENTS = 6;
    struct Client { int id; Conn &c; std::mutex m; std::condition_variable cv; std::deque<std::string> q; bool end = false; Client(int i, Conn &k) : id(i), c(k) {}
        void put(const std::string &b, bool drop) { std::lock_guard<std::mutex> g(m); if (drop && q.size() > 2) return; if (q.size() >= 64) { end = true; c.end(); } else q.push_back(b); cv.notify_all(); }
        bool raw(int op, const std::string &d) { std::string h; h += (char) (128 | op); size_t n = d.size(); if (n < 126) h += (char) n; else if (n < 65536) { h += (char) 126; h += (char) (n >> 8); h += (char) n; } else { h += (char) 127; for (int i = 7; i >= 0; i--) h += (char) ((uint64_t) n >> (8 * i)); } std::lock_guard<std::mutex> g(c.wm); return c.raw(h) && c.raw(d); }
        void run() { while (true) { std::string b; { std::unique_lock<std::mutex> g(m); cv.wait(g, [&] { return end || !q.empty(); }); if (end) return; b = std::move(q.front()); q.pop_front(); } if (!raw(1, b)) { c.end(); return; } } }
        void close() { { std::lock_guard<std::mutex> g(m); end = true; } cv.notify_all(); c.end(); } };
    std::mutex mx; std::map<int, std::shared_ptr<Client>> clients; std::atomic<int> ids{0}, bad{0}; std::atomic<int64_t> lock{0}; std::string kod; Listener srv;
    static int64_t now() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    static std::string fresh() { std::random_device r; std::string s; for (int i = 0; i < 6; i++) s += (char) ('0' + r() % 10); return s; }
    bool ok(const std::string &k) { if (now() < lock) return false; if (secretEq(k, code())) { bad = 0; return true; } if (!k.empty() && ++bad >= 8) { bad = 0; lock = now() + 60000; } return false; }
public:
    static constexpr int PORT = 8777;
    std::function<bool(const std::string &, std::string &)> file; std::function<std::string()> boot; std::function<void(int, int)> joined, left; std::function<void(int, const std::string &)> msg;
    void init(const std::string &saved) { kod = saved.size() == 6 && std::all_of(saved.begin(), saved.end(), [](char c) { return isdigit((uint8_t) c); }) ? saved : fresh(); }
    std::string code() { std::lock_guard<std::mutex> g(mx); return kod; }
    std::string renew() { std::lock_guard<std::mutex> g(mx); kod = fresh(); for (auto &c : clients) c.second->close(); return kod; }
    bool running() { return srv.running(); }
    int port() { return srv.port; }
    int count() { std::lock_guard<std::mutex> g(mx); return (int) clients.size(); }
    bool start() { return running() || srv.open(PORT, 8, false, [this](Conn &c) { serve(c); }, [](const sockaddr_in &a) { uint32_t x = ntohl(a.sin_addr.s_addr); return x >> 24 == 10 || x >> 24 == 127 || x >> 20 == 0xAC1 || x >> 16 == 0xC0A8 || x >> 16 == 0xA9FE; }); }
    void stop() { srv.close(); std::lock_guard<std::mutex> g(mx); for (auto &c : clients) c.second->close(); }
    void send(const std::string &t, int except, bool drop) { std::lock_guard<std::mutex> g(mx); for (auto &c : clients) if (c.first != except) c.second->put(t, drop); }
    void sendTo(int id, const std::string &t) { std::lock_guard<std::mutex> g(mx); auto i = clients.find(id); if (i != clients.end()) i->second->put(t, false); }
    /** Adresy počítače v místních sítích. Virtuální karty (Hyper-V, VPN) jdou až na konec. */
    static std::vector<std::string> addresses() {
        std::vector<std::string> a, b; auto priv = [](uint32_t x) { return x >> 24 == 10 || x >> 20 == 0xAC1 || x >> 16 == 0xC0A8; };
#ifdef _WIN32
        ULONG n = 32768; std::vector<uint8_t> m(n); auto p = (IP_ADAPTER_ADDRESSES *) m.data(); ULONG r = GetAdaptersAddresses(AF_INET, GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_DNS_SERVER, nullptr, p, &n); if (r == ERROR_BUFFER_OVERFLOW) { m.resize(n); p = (IP_ADAPTER_ADDRESSES *) m.data(); r = GetAdaptersAddresses(AF_INET, GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_DNS_SERVER, nullptr, p, &n); }
        if (r == NO_ERROR) for (; p; p = p->Next) { if (p->OperStatus != IfOperStatusUp || p->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue; for (auto u = p->FirstUnicastAddress; u; u = u->Next) { auto s = (sockaddr_in *) u->Address.lpSockaddr; char t[64]; if (s->sin_family == AF_INET && priv(ntohl(s->sin_addr.s_addr)) && inet_ntop(AF_INET, &s->sin_addr, t, sizeof t)) (p->FirstGatewayAddress ? a : b).push_back(t); } }
#else
        ifaddrs *f = nullptr; if (!getifaddrs(&f)) { for (auto p = f; p; p = p->ifa_next) if (p->ifa_addr && p->ifa_addr->sa_family == AF_INET && !(p->ifa_flags & IFF_LOOPBACK)) { auto s = (sockaddr_in *) p->ifa_addr; char t[64]; if (priv(ntohl(s->sin_addr.s_addr)) && inet_ntop(AF_INET, &s->sin_addr, t, sizeof t)) a.push_back(t); } freeifaddrs(f); }
#endif
        a.insert(a.end(), b.begin(), b.end()); return a;
    }
private:
    void serve(Conn &c) {
        c.timeout(15000, 15000); Req q; while (q.read(c)) {
            if (q.method != "GET") { c.reply("405 Method Not Allowed", "text/plain", "", "", false); return; }
            std::string k; for (char x : q.arg("k")) if (isdigit((uint8_t) x)) k += x; bool keep = q.keep();
            if (q.path == "/ws") { std::string key = q.head("sec-websocket-key"), o = q.head("origin"); if (key.empty() || o != "http://" + q.head("host") || !ok(k) || count() >= (int) CLIENTS) { c.reply("403 Forbidden", "text/plain", "", "", false); return; } socket(c, key, k); return; }
            std::string b; if (q.path == "/") {
                if (ok(k)) { file("index.html", b); std::string s = boot(), t; for (char x : s) if (x == '<') t += "\\u003c"; else t += x; const std::string m = "<script src=\"i18n.js\">"; size_t i = b.find(m); if (i != std::string::npos) b.insert(i, "<script>" + t + "</script><script src=\"most.js\"></script>"); }
                else { file("kod.html", b); size_t i = b.find("@CHYBA@"); if (i != std::string::npos) b.replace(i, 7, now() < lock ? "2" : k.empty() ? "0" : "1"); }
                if (!c.reply("200 OK", "text/html; charset=utf-8", "Cache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nX-Frame-Options: DENY\r\n", b, keep)) return;
            } else {
                std::string n = q.path.substr(1); const char *t = mime(n); if (!t || !plain(n) || !file(n, b)) { if (!c.reply("404 Not Found", "text/plain", "", "", keep)) return; }
                else { long f = -1, e = -1; std::string r = q.head("range"); if (sscanf(r.c_str(), "bytes=%ld-%ld", &f, &e) >= 1 && f >= 0 && f < (long) b.size()) { if (e < f || e >= (long) b.size()) e = (long) b.size() - 1; if (!c.reply("206 Partial Content", t, "Content-Range: bytes " + std::to_string(f) + "-" + std::to_string(e) + "/" + std::to_string(b.size()) + "\r\n", b.substr(f, e - f + 1), keep)) return; } else if (!c.reply("200 OK", t, "Cache-Control: no-cache\r\nAccept-Ranges: bytes\r\n", b, keep)) return; }
            }
            if (!keep) return;
        }
    }
    void socket(Conn &c, const std::string &key, const std::string &k) {
        std::string a = sha1(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"); if (!c.raw("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " + b64((const uint8_t *) a.data(), a.size()) + "\r\n\r\n")) return;
        c.timeout(12000, 15000); auto cl = std::make_shared<Client>(++ids, c); { std::lock_guard<std::mutex> g(mx); if (k != kod || !running()) return; clients[cl->id] = cl; joined(cl->id, (int) clients.size()); } std::thread w([cl] { cl->run(); });
        std::string text, mk, d; while (true) { int h = c.get(), l = c.get(); if (h < 0 || l < 0 || !(l & 128)) break; int op = h & 15; uint64_t n = l & 127; if (n >= 126) { int m = n == 126 ? 2 : 8; n = 0; while (m--) { int x = c.get(); if (x < 0) { n = MAX + 1; break; } n = n << 8 | x; } } if (n + text.size() > MAX || (op > 7 && n > 125) || !c.read(mk, 4) || !c.read(d, n)) break; for (size_t i = 0; i < d.size(); i++) d[i] ^= mk[i & 3];
            if (op == 8) break; if (op == 9) { cl->raw(10, d); continue; } if (op == 10) continue; text += d; if (!(h & 128)) continue; std::string t; t.swap(text); if (t != "p") msg(cl->id, t); }
        cl->close(); w.join(); std::lock_guard<std::mutex> g(mx); if (clients.erase(cl->id)) left(cl->id, (int) clients.size());
    }
};

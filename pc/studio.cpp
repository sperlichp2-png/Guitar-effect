// Aparátové studio pro Windows 11. Stejné obrazovky a stejné zvukové jádro jako v telefonu.
// Program si pro vlastní okno pustí malý server dostupný jen z tohoto počítače a jen s náhodným klíčem;
// stránka přes něj volá to, co v telefonu dodává Android (pc.js nahrazuje most window.A).
#define MINIAUDIO_IMPLEMENTATION
#include "sit.h"
#include "zvuk.h"
#include "dalka.h"
#include "klic.h"
#include "system.h"
#include "json.hpp"
#ifdef _WIN32
#include "okno.h"
#endif
#ifndef VERZE
#define VERZE "1.0.0"
#endif
using json = nlohmann::json;
static const std::string REPO = "sperlichp2-png/Guitar-effect", SOUBOR = "aparatove-studio.exe";

/** Soubory appky zabalené do programu (pc/zabal.py): jméno, délka, obsah. */
struct Pack {
    std::map<std::string, std::pair<const char *, size_t>> f; std::string own;
    bool load(const char *p, size_t n) { if (n < 8 || memcmp(p, "STU1", 4)) return false; uint32_t c, l; memcpy(&c, p + 4, 4); size_t o = 8, d = 0; std::vector<std::pair<std::string, uint32_t>> v; while (c--) { uint16_t k; memcpy(&k, p + o, 2); std::string s(p + o + 2, k); memcpy(&l, p + o + 2 + k, 4); o += 6 + k; v.push_back({s, l}); } for (auto &x : v) { f[x.first] = {p + o + d, x.second}; d += x.second; } return o + d <= n; }
    bool open() {
#ifdef _WIN32
        HRSRC r = FindResourceW(nullptr, L"ZDROJE", (LPCWSTR) RT_RCDATA); if (!r) return false; return load((const char *) LockResource(LoadResource(nullptr, r)), SizeofResource(nullptr, r));
#else
        const char *e = getenv("STUDIO_ZDROJE"); return slurp(e ? e : "zdroje.bin", own) && load(own.data(), own.size());
#endif
    }
    bool get(const std::string &n, std::string &o) const { auto i = f.find(n); if (i == f.end()) return false; o.assign(i->second.first, i->second.second); return true; }
    std::vector<uint8_t> bytes(const std::string &n) const { auto i = f.find(n); if (i == f.end()) return {}; auto p = (const uint8_t *) i->second.first; return {p, p + i->second.second}; }
};

/** Fronta práce. Řetězec má jedno vlákno, aby zůstalo zachované pořadí změn. */
struct Pool {
    std::mutex m; std::condition_variable cv; std::deque<std::function<void()>> q;
    explicit Pool(int n) { while (n--) std::thread([this] { while (true) { std::function<void()> f; { std::unique_lock<std::mutex> g(m); cv.wait(g, [&] { return !q.empty(); }); f = std::move(q.front()); q.pop_front(); } try { f(); } catch (...) { } } }).detach(); }
    void run(std::function<void()> f) { { std::lock_guard<std::mutex> g(m); q.push_back(std::move(f)); } cv.notify_one(); }
};

class Studio {
public:
    Pack zdroje; Zvuk z; Midi midi; Dalka dalka; Pool rigs{1}, io{3}; fs::path dir = dataDir(); std::string token = hex(noise(24)); Listener srv; std::function<void(const std::string &)> authWin; std::function<void()> minimize, restart;

    bool begin() {
        std::error_code e; for (auto d : {"nam", "ir", "rec"}) fs::create_directories(dir / d, e); if (!zdroje.open()) return false; load();
        rigs.run([this] {
            std::string t; zdroje.get("trims.txt", t); std::istringstream s(t); std::string n; float v; while (s >> n >> v) trims[n] = v;
            auto b = zdroje.bytes("skola/kapela.bin"); if (kit.load(b.data(), b.size())) z.eng.drums.kit(kit); std::vector<float> x; float sr = 0; b = zdroje.bytes("demo/riff.wav"); if (gtr::parseWav(b.data(), b.size(), x, sr)) { x.resize(std::min<size_t>(x.size(), 96000)); z.eng.testDi = x; }
        });
        z.note = [this](const std::string &t) { say("pcInfo", t); }; z.changed = [this] { say("devices", ""); };
        dalka.init(pref("dalKod")); dalka.file = [this](const std::string &n, std::string &o) { return zdroje.get(n, o); }; dalka.boot = [this] {
            json p = json::object(); for (auto k : {"ped", "user", "fav", "opt", "glob", "lib", "bpm", "qf", "dp", "src", "cur", "lang"}) { std::string v = pref(k); if (!v.empty()) p[k] = v; } p["seen"] = "1";   // přihlášení k TONE3000 mezi nimi není
            return "const DST=" + txt({{"k", dalka.code()}, {"p", p}, {"d", devices()}, {"v", version()}, {"m", midi.list()}, {"pc", 1}}); };
        dalka.joined = [this](int i, int n) { say("dal", json::array({"in", i, n})); }; dalka.left = [this](int i, int n) { say("dal", json::array({"out", i, n})); }; dalka.msg = [this](int i, const std::string &t) { say("dal", json::array({"msg", i, t})); };
        midi.msg = [this](int s, int a, int b) { say("midi", json::array({s, a, b})); }; midi.state = [this](const std::string &t) { say("midiState", t); }; midi.lost = [this](const std::string &n) { say("midiOff", n); }; midi.start();
        table(); std::thread([this] { while (true) { std::this_thread::sleep_for(std::chrono::milliseconds(400)); flush(); } }).detach();
        return srv.open(47811, 40, true, [this](Conn &c) { serve(c); });
    }
    std::string url() const { return "http://127.0.0.1:" + std::to_string(srv.port) + "/?t=" + token; }
    std::string origin() const { return "http://127.0.0.1:" + std::to_string(srv.port); }
    void end() { dalka.stop(); midi.stop(); if (z.rec.run) z.rec.stop(z.eng); z.stop(); flush(); }
    void say(const std::string &e, const json &d) { { std::lock_guard<std::mutex> g(em); if (evq.size() > 400) evq.pop_front(); evq.push_back(txt(json::array({e, d}))); } ecv.notify_all(); }
    std::string pref(const std::string &k) { std::lock_guard<std::mutex> g(pm); auto i = prefs.find(k); return i == prefs.end() ? "" : i->second; }
    void setPref(const std::string &k, const std::string &v) { std::lock_guard<std::mutex> g(pm); if (prefs[k] != v) { prefs[k] = v; dirty = true; } }

private:
    std::mutex pm, em; std::condition_variable ecv; std::deque<std::string> evq; int evGen = 0; std::map<std::string, std::string> prefs; bool dirty = false; std::map<std::string, float> trims; gtr::GuitarBank kit; bool schoolReady = false; std::map<std::string, std::function<json(const json &)>> t;
    std::mutex um; std::string uUrl, uSig, uHash; int64_t uSize = 0; int uCode = 0; bool uBusy = false;
    static std::string txt(const json &j) { return j.dump(-1, ' ', false, json::error_handler_t::replace); }

    void load() { std::string s; if (!slurp(dir / "nastaveni.json", s)) return; auto j = json::parse(s, nullptr, false); if (j.is_object()) for (auto &x : j.items()) if (x.value().is_string()) prefs[x.key()] = x.value(); }
    void flush() { std::string s; { std::lock_guard<std::mutex> g(pm); if (!dirty) return; dirty = false; s = txt(json(prefs)); } if (!spill(dir / "nastaveni.json", s)) { std::lock_guard<std::mutex> g(pm); dirty = true; } }
    static std::string version() { std::string v = VERZE; return v.substr(v.rfind('.') + 1) + "|" + v; }
    std::string devices() { json a = json::array(); for (auto &d : z.devices()) a.push_back({{"id", d.id}, {"in", d.in}, {"kind", d.kind}, {"name", d.name}, {"key", d.key}, {"asio", d.asio}, {"def", d.def}, {"card", d.card}}); return txt(a); }

    // --- aparáty a reproboxy ---
    static bool gearId(const std::string &id) { return id.rfind("u:", 0) == 0 && id.size() < 120 && id.find_first_of("/\\:*?\"<>|", 2) == std::string::npos && id.find("..") == std::string::npos; }
    void store(const std::string &name, const std::string &d, const std::string &title, const std::string &src) {
        bool ir = d.size() > 4 && !d.compare(0, 4, "RIFF"); int32_t h = 1; for (char c : d) h = (int32_t) (31u * (uint32_t) h + (uint32_t) (int32_t) (signed char) c); char x[16]; snprintf(x, sizeof x, "%x", (uint32_t) h);   // stejné jméno jako v telefonu, zálohy jdou přenášet
        std::string f; { std::u16string w; for (size_t i = 0; i < name.size();) { unsigned char c = name[i]; int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; f += n == 1 && (isalnum(c) || c == '.' || c == '_' || c == '-') ? std::string(1, (char) c) : n == 4 ? "__" : "_"; i += n; } } f = std::string(x) + "-" + f; if (f.size() > 80) f.resize(80); const std::string id = "u:" + f;
        if (!z.eng.addAsset(id, (const uint8_t *) d.data(), d.size(), 1000) || !spill(dir / (ir ? "ir" : "nam") / P(f), d)) { say("noImport", name); return; }
        float tr = ir ? 0 : z.eng.assetTrim(id); setPref("trim:" + id, std::to_string(tr)); std::string n = title; if (n.empty()) { n = name; for (auto e : {".nam", ".wav", ".json"}) if (ends(n, e)) n.resize(n.size() - strlen(e)); }
        say("import", {{"id", id}, {"n", n}, {"k", ir ? "ir" : "amp"}, {"t", tr}, {"src", src}});
    }
    void ensure(const std::string &n, bool ir) {
        if (n.empty() || z.eng.hasAsset(n)) return; std::vector<uint8_t> b; std::string s; if (gearId(n)) { if (slurp(dir / (ir ? "ir" : "nam") / P(n.substr(2)), s)) b.assign(s.begin(), s.end()); } else b = zdroje.bytes((ir ? "cab/" : "amp/") + n + (ir ? ".wav" : ".bin"));
        if (b.empty()) { say("missing", n); return; } auto i = trims.find(n); float tr = 0; if (i != trims.end()) tr = i->second; else { std::string v = pref("trim:" + n); if (!v.empty()) tr = std::stof(v); } z.eng.addAsset(n, b.data(), b.size(), tr);
    }
    void rig(const std::string &txt) { std::istringstream s(txt); std::string l; while (std::getline(s, l)) { std::vector<std::string> p; size_t a = 0, b; while ((b = l.find('|', a)) != std::string::npos) { p.push_back(l.substr(a, b - a)); a = b + 1; } p.push_back(l.substr(a)); if (p.size() < 6) continue; bool ir = p[1] == "cab"; if (ir || p[1] == "amp" || p[1] == "dual" || p[1] == "cap") { ensure(p[3], ir); ensure(p[4], ir); } } z.eng.setRig(txt); }
    void schoolLoad() { if (schoolReady) return; auto b = zdroje.bytes("skola/kytara.bin"); schoolReady = z.school.bank.load(b.data(), b.size()); }

    // --- internet ---
    static std::string hostOf(const std::string &u) { if (u.rfind("https://", 0)) return ""; size_t e = u.find_first_of("/?#", 8); std::string h = lower(u.substr(8, e == std::string::npos ? e : e - 8)); return h.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-") == std::string::npos ? h : ""; }
    static bool t3host(const std::string &h) { return h == "tone3000.com" || ends(h, ".tone3000.com"); }
    static bool allowed(const std::string &u) { std::string h = hostOf(u); return t3host(h) || h == "raw.githubusercontent.com"; }
    /** Sleduje přesměrování jen na https a přihlášení posílá výhradně na TONE3000. */
    static Http fetch(std::string url, std::string method = "GET", std::string body = "", const std::string &bearer = "", std::vector<std::string> head = {}, const std::function<bool(const char *, size_t, int64_t)> &sink = nullptr) {
        Http r; for (int i = 0; i < 6; i++) { std::string h = hostOf(url); if (h.empty()) return {}; auto hd = head; if (!bearer.empty() && t3host(h)) hd.push_back("Authorization: Bearer " + bearer); if (!body.empty()) hd.push_back("Content-Type: application/x-www-form-urlencoded"); r = ask(method, url, body, hd, sink); if (r.code < 301 || r.code > 308 || r.code == 304 || r.location.empty()) return r; url = r.location[0] == '/' ? "https://" + h + r.location : r.location; if (r.code < 307) { method = "GET"; body.clear(); } } return {};
    }
    static bool linkOk(const std::string &u) { static const std::vector<std::string> L = {"www.youtube.com", "www.justinguitar.com", "troygrady.com", "tomovhxtv.vhx.tv", "martymusic.com", "guitarworld.com", "truefire.com", "onlinekurzyzdarma.cz", "www.frontiersin.org", "pixabay.com", "www.alza.cz", "www.thomann.cz", "www.thomann.de", "www.datart.cz", "allegro.cz", "www.behringer.com"}; std::string h = hostOf(u); return std::find(L.begin(), L.end(), h) != L.end() || u.rfind("https://github.com/" + REPO + "/", 0) == 0; }

    // --- aktualizace z vydání na GitHubu ---
    void upErr(const std::string &e) { say("upd", {{"st", "err"}, {"t", e}}); }
    static int myCode() { return std::stoi(version()); }
    std::string find() {
        const char *test = getenv("STUDIO_AKTUALIZACE"); json o; Http r; if (test) { std::string s; if (!slurp(test, s)) return "Nejde se připojit na GitHub. Zkontroluj internet."; r.code = 200; r.body = s; } else r = fetch("https://api.github.com/repos/" + REPO + "/releases/latest", "GET", "", "", {"Accept: application/vnd.github+json"});
        if (!r.code) return "Nejde se připojit na GitHub. Zkontroluj internet."; if (r.code != 200) return "GitHub neodpověděl (" + std::to_string(r.code) + "). Zkus to za chvíli."; o = json::parse(r.body, nullptr, false); if (!o.is_object()) return "Odpověď z GitHubu nedává smysl. Zkus to za chvíli.";
        std::string tag = o.value("tag_name", ""), u, s, h; int64_t n = 0; if (tag.size() < 6 || tag[0] != 'v' || tag.find_first_not_of("0123456789.", 1) != std::string::npos) return "Odpověď z GitHubu nedává smysl. Zkus to za chvíli."; const std::string base = "https://github.com/" + REPO + "/releases/download/";
        for (auto &a : o["assets"]) { std::string m = a.value("name", ""), l = a.value("browser_download_url", ""); if (l.rfind(base, 0) && !test) continue; if (m == SOUBOR) { u = l; n = a.value("size", (int64_t) 0); if (a.contains("digest") && a["digest"].is_string()) h = a["digest"]; if (h.rfind("sha256:", 0) == 0) h = h.substr(7); } if (m == SOUBOR + ".podpis") s = l; }
        int code = std::stoi(tag.substr(tag.rfind('.') + 1)); { std::lock_guard<std::mutex> g(um); uUrl = u; uSig = s; uHash = h; uSize = n; uCode = code; } if (pref("updCode") != std::to_string(code)) { std::error_code e; fs::remove(dir / "aktualizace.exe", e); }
        std::string body = o.contains("body") && o["body"].is_string() ? o["body"].get<std::string>() : ""; say("upd", {{"st", "info"}, {"code", u.empty() || s.empty() ? myCode() : code}, {"name", tag.substr(1)}, {"notes", body}, {"size", n}}); return "";
    }
    void updGet() {
        { std::lock_guard<std::mutex> g(um); if (uBusy) return; uBusy = true; } struct Off { Studio *s; ~Off() { std::lock_guard<std::mutex> g(s->um); s->uBusy = false; } } off{this};
        if (uUrl.empty()) { std::string e = find(); if (!e.empty()) return upErr(e); } if (uUrl.empty() || uSig.empty()) return upErr("U posledního vydání chybí verze pro počítač."); std::string b; int last = -1; bool test = getenv("STUDIO_AKTUALIZACE") != nullptr, ok;
        auto grab = [&](const std::string &u, std::string &o, bool bar) { if (test && u.rfind("file:", 0) == 0) return slurp(P(u.substr(5)), o); auto r = fetch(u, "GET", "", "", {}, [&](const char *p, size_t n, int64_t) { o.append(p, n); if ((int64_t) o.size() > uSize + 4096) return false; if (bar && uSize > 0) { int v = (int) (99 * (int64_t) o.size() / uSize); if (v != last) { last = v; say("upd", {{"st", "get"}, {"p", v}}); } } return true; }); return r.code == 200; };
        ok = grab(uUrl, b, true); if (!ok) { uUrl.clear(); return upErr("Stahování se přerušilo. Zkus to znovu."); } std::string h = sha256(b), sig; if ((int64_t) b.size() != uSize || (!uHash.empty() && hex(h) != uHash)) { uUrl.clear(); return upErr("Soubor se stáhl poškozený. Zkus to znovu."); }
        if (!grab(uSig, sig, false) || !signedOk(h, sig, KLIC, sizeof KLIC)) return upErr("Stažený soubor nemá platný podpis, proto ho neinstaluju."); if (uCode <= myCode()) return upErr("Tuhle verzi už máš.");
        if (!spill(dir / "aktualizace.exe", b)) return upErr("Soubor se nepodařilo uložit. Uvolni místo na disku."); setPref("updCode", std::to_string(uCode)); say("upd", {{"st", "ready"}});
    }
    bool updReady() { std::error_code e; if (!fs::exists(dir / "aktualizace.exe", e)) return false; std::string c = pref("updCode"); if (!c.empty() && std::stoi(c) > myCode()) return true; fs::remove(dir / "aktualizace.exe", e); return false; }

    // --- nahrávky ---
    static std::string safeName(std::string s) { for (auto &c : s) if ((unsigned char) c < 32 || strchr("<>:\"/\\|?*", c)) c = '-'; while (!s.empty() && (s.back() == ' ' || s.back() == '.')) s.pop_back(); return s.empty() ? "Nahravka" : s; }
    fs::path recPath(const std::string &u) { if (u.rfind("rec:", 0) || u.find_first_of("/\\:", 4) != std::string::npos || u.find("..") != std::string::npos || !ends(u, ".wav")) return {}; return musicDir() / P(u.substr(4)); }
    std::string publish(const char *from, const std::string &name) { std::error_code e; fs::create_directories(musicDir(), e); std::string n = name; for (int i = 2; fs::exists(musicDir() / P(n + ".wav"), e); i++) n = name + " " + std::to_string(i); fs::copy_file(dir / "rec" / from, musicDir() / P(n + ".wav"), e); return e ? "" : "rec:" + n + ".wav"; }

    void table() {
        auto f = [](const json &a, size_t i) { return i < a.size() && a[i].is_number() ? a[i].get<float>() : i < a.size() && a[i].is_boolean() ? (a[i].get<bool>() ? 1.f : 0.f) : 0.f; }; auto n = [f](const json &a, size_t i) { return i < a.size() && a[i].is_number_integer() ? a[i].get<int>() : (int) f(a, i); }; auto b = [f](const json &a, size_t i) { return f(a, i) != 0; }; auto s = [](const json &a, size_t i) { return i < a.size() && a[i].is_string() ? a[i].get<std::string>() : std::string(); };
        t["devices"] = [=, this](const json &) { return devices(); };
        t["start"] = [=, this](const json &a) { return z.start(n(a, 0), n(a, 1), b(a, 2), n(a, 4)); };
        t["stop"] = [=, this](const json &) { z.stop(); return json(); };
        t["status"] = [=, this](const json &) { return z.status(); };
        t["panel"] = [=, this](const json &) { return z.panel(); };
        t["global"] = [=, this](const json &a) { int i = n(a, 0); if (i >= 0 && i < gtr::NG) z.eng.g[i] = f(a, 1); return json(); };
        t["rig"] = [=, this](const json &a) { rigs.run([this, x = s(a, 0)] { rig(x); }); return json(); };
        t["param"] = [=, this](const json &a) { rigs.run([this, u = n(a, 0), i = n(a, 1), v = f(a, 2)] { z.eng.setParam(u, i, v); }); return json(); };
        t["on"] = [=, this](const json &a) { rigs.run([this, u = n(a, 0), v = b(a, 1)] { z.eng.setOn(u, v); }); return json(); };
        t["demo"] = [=, this](const json &a) { rigs.run([this, x = s(a, 0)] { auto d = zdroje.bytes("demo/" + x + ".wav"); std::vector<float> o; float sr = 0; if (!d.empty() && gtr::parseWav(d.data(), d.size(), o, sr)) z.setDemo(std::move(o)); }); return json(); };
        t["lesson"] = [=, this](const json &a) { rigs.run([this, x = s(a, 0), m = n(a, 1), c = n(a, 2), p = n(a, 3), v = f(a, 4)] { if (m > 0) { schoolLoad(); if (!z.school.put(x.c_str())) return; } z.school.go(m, c, p, v); }); return json(); };
        t["band"] = [=, this](const json &a) { rigs.run([this, x = s(a, 0)] { schoolLoad(); std::vector<int16_t> o; bool ok = gtr::Band::render(x.c_str(), z.school, kit, o); if (ok) z.eng.track.put(std::move(o), true); say("band", ok ? "ok" : ""); }); return json(); };
        t["transpose"] = [=, this](const json &a) { z.eng.track.semi = f(a, 0); return json(); };
        t["link"] = [=, this](const json &a) { if (linkOk(s(a, 0)) && !openUrl(s(a, 0))) say("noLink", ""); return json(); };
        t["lessonHits"] = [=, this](const json &) { return z.school.takeHits(); };
        t["source"] = [=, this](const json &a) { z.source = n(a, 0); return json(); };
        t["channel"] = [=, this](const json &a) { z.inCh = n(a, 0); return json(); };
        t["pitch"] = [=, this](const json &) { return z.eng.detectPitch(); };
        t["latencyTest"] = [=, this](const json &) { z.startTest(); return json(); };
        t["loop"] = [=, this](const json &a) { z.eng.loop.alloc(); z.eng.loop.cmd = n(a, 0); return json(); };
        t["loopVol"] = [=, this](const json &a) { z.eng.loop.vol = f(a, 0); return json(); };
        t["drums"] = [=, this](const json &a) { auto &d = z.eng.drums; d.bpm = f(a, 1); d.vol = f(a, 2); d.pat = n(a, 0); return json(); };
        t["track"] = [=, this](const json &a) { auto &k = z.eng.track; int q = n(a, 1); if (q >= 0) k.seek = q; k.speed = f(a, 2); k.vol = f(a, 3); if (!k.wrap) { k.la = n(a, 4); k.lb = n(a, 5); } k.play = n(a, 0) != 0; return json(); };
        t["measure"] = [=, this](const json &a) { auto &g = z.eng; g.measOn = false; std::this_thread::sleep_for(std::chrono::milliseconds(30)); if (n(a, 0)) { g.meas.clear(); g.measOn = true; return json(""); } std::ostringstream o; for (float x : g.meas.get()) o << x << ","; return json(o.str()); };
        t["trackBands"] = [=, this](const json &a) { int x = n(a, 0), y = n(a, 1); auto &k = z.eng.track; gtr::Bands m; std::lock_guard<std::mutex> g(k.mx); int c = (int) k.d.size() / 2; if (x < 0 || y <= x) { x = 0; y = c; } y = std::min(y, std::min(c, x + 48000 * 60)); for (int i = x; i < y; i++) m.add((k.d[2 * (size_t) i] + k.d[2 * (size_t) i + 1]) / 65536.f); std::ostringstream o; for (float v : m.get()) o << v << ","; return o.str(); };
        t["save"] = [=, this](const json &a) { std::string k = s(a, 0); if (k.rfind("trim:", 0) && k != "updCode" && k != "dalKod") setPref(k, s(a, 1)); return json(); };
        t["home"] = [=, this](const json &) { if (minimize) minimize(); return json(); };
        t["web"] = [=, this](const json &a) { if (allowed(s(a, 0))) openUrl(s(a, 0)); return json(); };
        t["remove"] = [=, this](const json &a) { std::string id = s(a, 0); if (gearId(id)) { z.eng.forget(id); std::error_code e; fs::remove(dir / (b(a, 1) ? "ir" : "nam") / P(id.substr(2)), e); } return json(); };
        t["download"] = [=, this](const json &a) { std::string u = s(a, 0), m = s(a, 1), title = s(a, 2), be = s(a, 3), src = s(a, 4); if (!allowed(u)) { say("noDownload", title); return json(); } io.run([=, this] { auto r = fetch(u, "GET", "", be); if (r.code != 200) say("noDownload", r.code ? title + " (" + std::to_string(r.code) + ")" : title); else store(m, r.body, title, src); }); return json(); };
        t["http"] = [=, this](const json &a) { int id = n(a, 0); std::string m = s(a, 1), u = s(a, 2), y = s(a, 3), be = s(a, 4); if (allowed(u) && (m == "GET" || m == "POST" || m == "PATCH" || m == "DELETE" || m == "PUT")) io.run([=, this] { auto r = fetch(u, m, y, be); say("http", {{"id", id}, {"code", r.code}, {"body", r.body}}); }); return json(); };
        t["auth"] = [=, this](const json &a) { if (allowed(s(a, 0)) && authWin) authWin(s(a, 0)); return json(); };
        t["pkce"] = [=, this](const json &) { std::string r = noise(48), v = b64((const uint8_t *) r.data(), r.size(), true), h = sha256(v); return v + " " + b64((const uint8_t *) h.data(), h.size(), true); };
        t["updCheck"] = [=, this](const json &) { io.run([this] { std::string e = find(); if (!e.empty()) upErr(e); }); return json(); };
        t["updGet"] = [=, this](const json &) { io.run([this] { updGet(); }); return json(); };
        t["updReady"] = [=, this](const json &) { return updReady(); };
        t["updInstall"] = [=, this](const json &) { if (!updReady() || !restart) return json(false); io.run([this] { restart(); }); return json(true); };
        t["dalStart"] = [=, this](const json &) { setPref("dalKod", dalka.code()); return dalka.start(); };
        t["dalStop"] = [=, this](const json &) { dalka.stop(); return json(); };
        t["dalRenew"] = [=, this](const json &) { setPref("dalKod", dalka.renew()); return json(); };
        t["dalInfo"] = [=, this](const json &) { return txt({{"on", dalka.running() ? 1 : 0}, {"port", dalka.port()}, {"code", dalka.code()}, {"n", dalka.count()}, {"a", Dalka::addresses()}}); };
        t["dalSend"] = [=, this](const json &a) { dalka.send(s(a, 0), n(a, 1), b(a, 2)); return json(); };
        t["dalTo"] = [=, this](const json &a) { dalka.sendTo(n(a, 0), s(a, 1)); return json(); };
        t["dnd"] = [=, this](const json &) { openUrl("ms-settings:notifications"); return json(); };
        t["sound"] = [=, this](const json &) { openUrl("ms-settings:sound"); return json(); };
        t["mic"] = [=, this](const json &) { openUrl("ms-settings:privacy-microphone"); return json(); };
        t["midiList"] = [=, this](const json &) { return midi.list(); };
        t["midiBluetooth"] = [=, this](const json &) { openUrl("ms-settings:bluetooth"); return json(); };
        t["recStart"] = [=, this](const json &a) { z.eng.recTools = b(a, 0); return z.rec.start(z.eng, S(dir / "rec" / "wet.wav").c_str(), S(dir / "rec" / "dry.wav").c_str()); };
        t["recStop"] = [=, this](const json &a) { io.run([this, m = safeName(s(a, 0)), dry = b(a, 1), title = s(a, 0)] { double x = z.rec.stop(z.eng); std::string u = x < .3 ? "" : publish("wet.wav", m); if (u.empty()) { say("noRec", ""); return; } say("rec", {{"n", title}, {"s", x}, {"u", u}, {"d", dry ? publish("dry.wav", m + " (čistá kytara)") : ""}}); }); return json(); };
        t["openRec"] = [=, this](const json &a) { fs::path p = recPath(s(a, 0)); std::error_code e; if (p.empty() || !fs::exists(p, e)) return json(false); if (b(a, 1)) showFile(p); else openUrl(S(p)); return json(true); };
        t["shortcut"] = [=, this](const json &) {
#ifdef _WIN32
            return desktopLink();
#else
            return false;
#endif
        };
    }

    // --- server pro vlastní okno ---
    std::string page() { std::string h; zdroje.get("index.html", h); json p = json::object(); { std::lock_guard<std::mutex> g(pm); for (auto &x : prefs) p[x.first] = x.second; } std::string j = txt({{"t", token}, {"v", version()}, {"p", p}}), q; for (char c : j) if (c == '<') q += "\\u003c"; else q += c; const std::string m = "<script src=\"i18n.js\">"; size_t i = h.find(m); if (i != std::string::npos) h.insert(i, "<script>const PCB=" + q + "</script><script src=\"pc.js\"></script>"); return h; }
    void serve(Conn &c) {
        c.timeout(600000, 15000); Req q; const std::string host = "127.0.0.1:" + std::to_string(srv.port), no = "Cache-Control: no-store\r\nReferrer-Policy: strict-origin-when-cross-origin\r\n"; while (q.read(c)) {
            bool keep = q.keep(); std::string o = q.head("origin"), b; auto deny = [&] { c.reply("403 Forbidden", "text/plain", "", "", false); }; if (q.head("host") != host || (!o.empty() && o != "http://" + host)) return deny();
            if (q.method == "GET") {
                if (q.path == "/") { if (!secretEq(q.arg("t"), token)) return deny(); if (!c.reply("200 OK", "text/html; charset=utf-8", no + "X-Frame-Options: DENY\r\n", page(), keep)) return; }
                else if (q.path == "/ev") { if (!secretEq(q.arg("t"), token)) return deny(); events(c); return; }
                else if (q.path == "/rec") { if (!secretEq(q.arg("t"), token)) return deny(); fs::path p = recPath(q.arg("u")); if (p.empty() || !slurp(p, b)) { if (!c.reply("404 Not Found", "text/plain", "", "", keep)) return; } else if (!c.reply("200 OK", "audio/wav", no, b, keep)) return; }
                else if (q.path == "/favicon.ico") { if (!c.reply("204 No Content", "image/png", "", "", keep)) return; }
                else { std::string n = q.path.substr(1); const char *y = mime(n); if (!y || !plain(n) || !zdroje.get(n, b)) { if (!c.reply("404 Not Found", "text/plain", "", "", keep)) return; } else if (!c.reply("200 OK", y, n == "yt.html" ? no : "Cache-Control: no-cache\r\n", b, keep)) return; }
            } else if (q.method == "POST") {
                if (!secretEq(q.head("x-t"), token)) return deny(); size_t n = (size_t) strtoull(q.head("content-length").c_str(), nullptr, 10); if (n > 700000000 || !c.read(b, n)) return; json r;
                if (q.path.rfind("/a/", 0) == 0) { auto i = t.find(q.path.substr(3)); json a = json::parse(b, nullptr, false); if (i == t.end() || !a.is_array()) { if (!c.reply("404 Not Found", "text/plain", "", "", keep)) return; continue; } r = i->second(a); }
                else if (q.path == "/gear") { std::string m = q.arg("n"); if (n > 60000000) say("noImport", m); else store(m, b, "", ""); }
                else if (q.path == "/track") { std::vector<int16_t> d(n / 2); memcpy(d.data(), b.data(), d.size() * 2); d.resize(d.size() & ~(size_t) 1); r = !d.empty(); if (!d.empty()) z.eng.track.put(std::move(d)); }
                else { if (!c.reply("404 Not Found", "text/plain", "", "", keep)) return; continue; }
                if (!c.reply("200 OK", "application/json; charset=utf-8", "Cache-Control: no-store\r\n", txt({{"r", r}}), keep)) return;
            } else return deny();
            if (!keep) return;
        }
    }
    /** Proud událostí do stránky (EventSource). Nová stránka převezme místo staré. */
    void events(Conn &c) {
        if (!c.raw("HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nCache-Control: no-store\r\nConnection: close\r\n\r\nretry: 300\n\n")) return; int g; { std::lock_guard<std::mutex> l(em); g = ++evGen; } ecv.notify_all();
        while (true) { std::string x; { std::unique_lock<std::mutex> l(em); ecv.wait_for(l, std::chrono::seconds(10), [&] { return g != evGen || !evq.empty(); }); if (g != evGen) return; while (!evq.empty()) { x += "data: " + evq.front() + "\n\n"; evq.pop_front(); } } if (x.empty()) x = ":\n\n"; if (!c.raw(x)) return; }
    }
};

#ifndef _WIN32
int main() { static Studio s; if (!s.begin()) { fprintf(stderr, "chybí zdroje\n"); return 1; } printf("%s\n", s.url().c_str()); fflush(stdout); while (true) std::this_thread::sleep_for(std::chrono::seconds(1)); }
#else
int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR cmd, int) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);   // okno WebView2 potřebuje tenhle režim, musí přijít dřív než zvuk
    std::wstring a = cmd; bool bez = a.find(L"--bez-okna") != std::wstring::npos, zk = bez || a.find(L"--zkouska") != std::wstring::npos, neu = a.find(L"--po-aktualizaci") != std::wstring::npos; WSADATA w; WSAStartup(MAKEWORD(2, 2), &w);
    // zkouška podpisu: --overit=soubor, výsledek je v návratovém kódu
    if (size_t v = a.find(L"--overit="); v != std::wstring::npos) { fs::path f = a.substr(v + 9), g = f; g += L".podpis"; std::string d, p; return slurp(f, d) && slurp(g, p) && signedOk(sha256(d), p, KLIC, sizeof KLIC) ? 0 : 3; }
    HANDLE one = CreateMutexW(nullptr, FALSE, zk ? L"Local\\AparatoveStudioZkouska" : L"Local\\AparatoveStudio"); DWORD r = WaitForSingleObject(one, neu ? 15000 : 0); if (r == WAIT_TIMEOUT) { if (HWND h = FindWindowW(Okno::CLS, nullptr)) { if (IsIconic(h)) ShowWindow(h, SW_RESTORE); SetForegroundWindow(h); } return 0; }
    static Studio s; if (!s.begin()) { MessageBoxW(nullptr, L"Program je poškozený, stáhni ho prosím znovu.", L"Aparátové studio", MB_ICONERROR); return 1; }
    fs::path me = selfPath(), old = me; old += L".stary"; std::thread([old] { std::error_code e; for (int i = 0; i < 120 && fs::exists(old, e); i++) { fs::remove(old, e); Sleep(500); } }).detach();   // antivir ho umí chvíli držet
    // Běžící program přepsat nejde, přejmenovat ano.
    s.restart = [me, old] { std::error_code e; fs::path n = s.dir / L"aktualizace.exe"; fs::remove(old, e); e.clear(); fs::rename(me, old, e); if (!e) { fs::rename(n, me, e); if (e) { e.clear(); fs::copy_file(n, me, e); } if (e) { std::error_code x; fs::rename(old, me, x); } } if (e) { s.say("noInstall", ""); return; }
        std::error_code x; fs::remove(n, x); s.end(); Okno::hide(); STARTUPINFOW i{}; i.cb = sizeof i; PROCESS_INFORMATION p{}; std::wstring c = L"\"" + me.wstring() + L"\" --po-aktualizaci" + (wcsstr(GetCommandLineW(), L"--bez-okna") ? L" --bez-okna" : L""); CreateProcessW(me.c_str(), c.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &i, &p); TerminateProcess(GetCurrentProcess(), 0); };
    if (zk) spill(s.dir / "adresa.txt", s.url()); if (bez) { while (true) Sleep(1000); }
    int rc = Okno::run(s.url(), s.origin(), s.dir, zk, [&](const std::string &u) { s.say("oauth", u); }, s.authWin, s.minimize, [&](const std::string &v) { if (v.empty()) return s.pref("okno"); s.setPref("okno", v); return v; }); s.end(); TerminateProcess(GetCurrentProcess(), (UINT) rc); return rc;
}
#endif

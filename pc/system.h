// Co se na Windows a při zkouškách na Linuxu dělá jinak: složky, stahování, otevření odkazu, ověření podpisu, MIDI.
#pragma once
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
#include "sit.h"
#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <shlobj.h>
#include <winhttp.h>
#include <knownfolders.h>
#else
#include <sys/wait.h>
#endif
namespace fs = std::filesystem;

inline fs::path P(const std::string &u8) { return fs::path(std::u8string(u8.begin(), u8.end())); }
inline std::string S(const fs::path &p) { auto s = p.u8string(); return {s.begin(), s.end()}; }
inline bool slurp(const fs::path &p, std::string &o) { std::ifstream f(p, std::ios::binary); if (!f) return false; o.assign(std::istreambuf_iterator<char>(f), {}); return true; }
/** Zapíše vedle a přejmenuje, aby po výpadku proudu nezůstal půlený soubor. */
inline bool spill(const fs::path &p, const std::string &d) { fs::path t = p; t += ".tmp"; { std::ofstream f(t, std::ios::binary | std::ios::trunc); f.write(d.data(), (std::streamsize) d.size()); f.flush(); if (!f) return false; } std::error_code e; fs::rename(t, p, e); return !e; }

struct Http { int code = 0; std::string body, location; };
#ifdef _WIN32
inline std::wstring W(const std::string &s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int) s.size(), nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int) s.size(), w.data(), n); return w; }
inline std::string U(const wchar_t *w) { int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr); std::string s(n > 0 ? n - 1 : 0, 0); if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), n, nullptr, nullptr); return s; }
inline fs::path folder(REFKNOWNFOLDERID id) { PWSTR w = nullptr; fs::path p; if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &w))) p = w; CoTaskMemFree(w); return p; }
inline fs::path dataDir() { if (auto e = _wgetenv(L"STUDIO_DATA")) return e; return folder(FOLDERID_LocalAppData) / L"Aparatove studio"; }
inline fs::path musicDir() { if (auto e = _wgetenv(L"STUDIO_DATA")) return fs::path(e) / L"Hudba"; return folder(FOLDERID_Music) / L"Aparatove studio"; }
/** Jeden dotaz přes https bez přesměrování; to si řídí volající, aby se přihlášení neposlalo na cizí adresu. */
inline Http ask(const std::string &method, const std::string &url, const std::string &body, const std::vector<std::string> &head, const std::function<bool(const char *, size_t, int64_t)> &sink) {
    Http r; std::wstring u = W(url), host(256, 0), path(8192, 0); URL_COMPONENTS c{}; c.dwStructSize = sizeof c; c.lpszHostName = host.data(); c.dwHostNameLength = 256; c.lpszUrlPath = path.data(); c.dwUrlPathLength = 8192; if (!WinHttpCrackUrl(u.c_str(), 0, 0, &c) || c.nScheme != INTERNET_SCHEME_HTTPS) return r;
    HINTERNET s = WinHttpOpen(L"AparatoveStudio", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0), k = nullptr, q = nullptr; if (!s) return r; WinHttpSetTimeouts(s, 15000, 15000, 30000, 30000);
    if ((k = WinHttpConnect(s, host.c_str(), c.nPort, 0)) && (q = WinHttpOpenRequest(k, W(method).c_str(), path.c_str(), nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE))) {
        DWORD no = WINHTTP_DISABLE_REDIRECTS; WinHttpSetOption(q, WINHTTP_OPTION_DISABLE_FEATURE, &no, sizeof no); std::string h; for (auto &x : head) h += x + "\r\n"; std::wstring wh = W(h);
        if (WinHttpSendRequest(q, wh.empty() ? nullptr : wh.c_str(), (DWORD) -1, body.empty() ? nullptr : (void *) body.data(), (DWORD) body.size(), (DWORD) body.size(), 0) && WinHttpReceiveResponse(q, nullptr)) {
            DWORD st = 0, n = sizeof st; WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &st, &n, nullptr); r.code = (int) st; wchar_t loc[4096]; n = sizeof loc; if (WinHttpQueryHeaders(q, WINHTTP_QUERY_LOCATION, nullptr, loc, &n, nullptr)) r.location = U(loc);
            int64_t len = -1; wchar_t cl[32]; n = sizeof cl; if (WinHttpQueryHeaders(q, WINHTTP_QUERY_CONTENT_LENGTH, nullptr, cl, &n, nullptr)) len = _wtoi64(cl);
            std::vector<char> b(65536); DWORD got = 0; bool ok = true; while (ok && (ok = WinHttpReadData(q, b.data(), (DWORD) b.size(), &got)) && got) { if (sink && r.code == 200) { if (!sink(b.data(), got, len)) ok = false; } else { r.body.append(b.data(), got); if (r.body.size() > 100000000) ok = false; } } if (!ok) r.code = 0;
        }
    }
    if (q) WinHttpCloseHandle(q); if (k) WinHttpCloseHandle(k); WinHttpCloseHandle(s); return r;
}
inline bool openUrl(const std::string &u) { return (INT_PTR) ShellExecuteW(nullptr, L"open", W(u).c_str(), nullptr, nullptr, SW_SHOWNORMAL) > 32; }
inline void showFile(const fs::path &p) { std::wstring a = L"/select,\"" + p.wstring() + L"\""; ShellExecuteW(nullptr, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOWNORMAL); }
/** Ověří podpis RSA (PKCS #1, SHA-256) veřejným klíčem appky. */
inline bool signedOk(const std::string &hash, const std::string &sig, const uint8_t *mod, size_t n) {
    BCRYPT_ALG_HANDLE a = nullptr; BCRYPT_KEY_HANDLE k = nullptr; std::string b(sizeof(BCRYPT_RSAKEY_BLOB) + 3 + n, 0); auto h = (BCRYPT_RSAKEY_BLOB *) b.data(); h->Magic = BCRYPT_RSAPUBLIC_MAGIC; h->BitLength = (ULONG) n * 8; h->cbPublicExp = 3; h->cbModulus = (ULONG) n; memcpy(b.data() + sizeof *h, "\x01\x00\x01", 3); memcpy(b.data() + sizeof *h + 3, mod, n); bool ok = false;
    if (!BCryptOpenAlgorithmProvider(&a, BCRYPT_RSA_ALGORITHM, nullptr, 0)) { if (!BCryptImportKeyPair(a, nullptr, BCRYPT_RSAPUBLIC_BLOB, &k, (PUCHAR) b.data(), (ULONG) b.size(), 0)) { BCRYPT_PKCS1_PADDING_INFO p{BCRYPT_SHA256_ALGORITHM}; ok = !BCryptVerifySignature(k, &p, (PUCHAR) hash.data(), (ULONG) hash.size(), (PUCHAR) sig.data(), (ULONG) sig.size(), BCRYPT_PAD_PKCS1); BCryptDestroyKey(k); } BCryptCloseAlgorithmProvider(a, 0); } return ok;
}
inline std::string noise(size_t n) { std::string s(n, 0); BCryptGenRandom(nullptr, (PUCHAR) s.data(), (ULONG) n, BCRYPT_USE_SYSTEM_PREFERRED_RNG); return s; }

/** MIDI pedály přes USB. Nové zařízení otevře samo, odpojené ohlásí. */
class Midi {
    struct Port { HMIDIIN h; std::string name; }; std::mutex mx; std::vector<Port> open; std::vector<std::string> seen; std::thread t; std::atomic<bool> quit{false};
    static void CALLBACK cb(HMIDIIN, UINT m, DWORD_PTR me, DWORD_PTR a, DWORD_PTR) { if (m == MIM_DATA && (a & 255) < 0xF0) ((Midi *) me)->msg((int) (a & 255), (int) (a >> 8 & 127), (int) (a >> 16 & 127)); }
    void scan() {
        std::vector<std::string> now; for (UINT i = 0; i < midiInGetNumDevs(); i++) { MIDIINCAPSW c; if (!midiInGetDevCapsW(i, &c, sizeof c)) now.push_back(U(c.szPname)); else now.push_back(""); } if (now == seen) return; seen = now; std::vector<std::string> gone; bool neu = false;
        { std::lock_guard<std::mutex> g(mx); for (size_t i = 0; i < open.size();) if (std::find(now.begin(), now.end(), open[i].name) == now.end()) { midiInReset(open[i].h); midiInClose(open[i].h); gone.push_back(open[i].name); open.erase(open.begin() + i); } else i++;
          for (UINT i = 0; i < now.size(); i++) { if (now[i].empty() || std::any_of(open.begin(), open.end(), [&](auto &p) { return p.name == now[i]; })) continue; HMIDIIN h; if (!midiInOpen(&h, i, (DWORD_PTR) cb, (DWORD_PTR) this, CALLBACK_FUNCTION)) { midiInStart(h); open.push_back({h, now[i]}); neu = true; } } }
        for (auto &n : gone) { state(list().empty() ? "Odpojeno: " + n : "Připojeno: " + list()); lost(n); } if (neu) state("Připojeno: " + list());
    }
public:
    std::function<void(int, int, int)> msg; std::function<void(const std::string &)> state, lost;
    void start() { t = std::thread([this] { while (!quit) { scan(); for (int i = 0; i < 20 && !quit; i++) Sleep(100); } }); }
    std::string list() { std::lock_guard<std::mutex> g(mx); std::string s; for (auto &p : open) s += (s.empty() ? "" : ", ") + p.name; return s; }
    void stop() { quit = true; if (t.joinable()) t.join(); std::lock_guard<std::mutex> g(mx); for (auto &p : open) { midiInReset(p.h); midiInClose(p.h); } open.clear(); }
};
#else
inline fs::path dataDir() { const char *e = getenv("STUDIO_DATA"); return e ? e : "/tmp/studio-pc"; }
inline fs::path musicDir() { return dataDir() / "Hudba"; }
/** Jen pro zkoušky: dotaz přes program curl. */
inline Http ask(const std::string &method, const std::string &url, const std::string &body, const std::vector<std::string> &head, const std::function<bool(const char *, size_t, int64_t)> &sink) {
    Http r; int p[2]; if (pipe(p)) return r; std::vector<std::string> a = {"curl", "-s", "-m", "60", "-A", "AparatoveStudio", "-X", method, "-w", "\n%{http_code} %{redirect_url}"}; for (auto &h : head) { a.push_back("-H"); a.push_back(h); } if (!body.empty()) { a.push_back("--data-raw"); a.push_back(body); } a.push_back(url); std::vector<char *> v; for (auto &x : a) v.push_back(x.data()); v.push_back(nullptr);
    pid_t c = fork(); if (!c) { dup2(p[1], 1); ::close(p[0]); ::close(p[1]); execvp("curl", v.data()); _exit(1); } ::close(p[1]); std::string o; char b[65536]; ssize_t n; while ((n = ::read(p[0], b, sizeof b)) > 0) o.append(b, n); ::close(p[0]); waitpid(c, nullptr, 0); size_t e = o.rfind('\n'); if (e == std::string::npos) return r; r.code = atoi(o.c_str() + e + 1); size_t s = o.find(' ', e); if (s != std::string::npos) r.location = o.substr(s + 1); o.resize(e); if (sink && r.code == 200) { for (size_t i = 0; i < o.size(); i += 65536) if (!sink(o.data() + i, std::min<size_t>(65536, o.size() - i), (int64_t) o.size())) { r.code = 0; break; } } else r.body = o; return r;
}
inline bool openUrl(const std::string &u) { std::ofstream(dataDir() / "otevreno.txt", std::ios::app) << u << "\n"; return true; }
inline void showFile(const fs::path &p) { openUrl("slozka:" + S(p)); }
inline bool signedOk(const std::string &, const std::string &sig, const uint8_t *, size_t) { return sig == "zkouska"; }
inline std::string noise(size_t n) { std::ifstream f("/dev/urandom", std::ios::binary); std::string s(n, 0); f.read(s.data(), (std::streamsize) n); return s; }
class Midi { public: std::function<void(int, int, int)> msg; std::function<void(const std::string &)> state, lost; void start() {} std::string list() { return ""; } void stop() {} };
#endif

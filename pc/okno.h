// Okno programu: WebView2, které je součástí Windows 11. Rozhraní je volané přímo podle pořadí funkcí z balíčku
// Microsoft.Web.WebView2, zavaděč (WebView2Loader.dll) je přibalený v programu.
#pragma once
#include <functional>
#include <string>
#include <deque>
#include <mutex>
#include <windows.h>
#include <dwmapi.h>
#include <objbase.h>
#include <shlobj.h>
#include "system.h"

inline fs::path selfPath() { std::wstring b(4096, 0); b.resize(GetModuleFileNameW(nullptr, b.data(), 4096)); return b; }
/** Zástupce na ploše. Ukazuje na soubor, ze kterého program běží. */
inline bool desktopLink() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); IShellLinkW *l = nullptr; bool ok = false; if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void **) &l))) { auto me = selfPath(); l->SetPath(me.c_str()); l->SetWorkingDirectory(me.parent_path().c_str()); l->SetDescription(L"Aparátové studio"); IPersistFile *f = nullptr; if (SUCCEEDED(l->QueryInterface(IID_IPersistFile, (void **) &f))) { ok = SUCCEEDED(f->Save((folder(FOLDERID_Desktop) / L"Aparátové studio.lnk").c_str(), TRUE)); f->Release(); } l->Release(); } CoUninitialize(); return ok;
}

namespace Okno {
static const wchar_t *CLS = L"AparatoveStudioOkno"; static constexpr COLORREF BG = RGB(15, 23, 19); static const wchar_t *REDIRECT = L"aparatovestudio://oauth/callback";
template <class... A> HRESULT call(void *o, int i, A... a) { return (*(HRESULT(STDMETHODCALLTYPE ***)(void *, A...)) o)[i](o, a...); }
inline void drop(void *o) { if (o) ((IUnknown *) o)->Release(); }
/** Zpětné volání s jednou funkcí Invoke(a, b). */
struct Cb {
    void **vt; LONG n = 1; IID iid; std::function<HRESULT(void *, void *)> f;
    static HRESULT STDMETHODCALLTYPE qi(Cb *t, REFIID r, void **o) { if (r == t->iid || r == IID_IUnknown) { *o = t; InterlockedIncrement(&t->n); return S_OK; } *o = nullptr; return E_NOINTERFACE; }
    static ULONG STDMETHODCALLTYPE add(Cb *t) { return InterlockedIncrement(&t->n); }
    static ULONG STDMETHODCALLTYPE rel(Cb *t) { LONG k = InterlockedDecrement(&t->n); if (!k) delete t; return k; }
    static HRESULT STDMETHODCALLTYPE inv(Cb *t, void *a, void *b) { return t->f(a, b); }
    Cb(const IID &i, std::function<HRESULT(void *, void *)> g) : iid(i), f(std::move(g)) { static void *V[] = {(void *) qi, (void *) add, (void *) rel, (void *) inv}; vt = V; }
};
static const IID ENV = {0x4e8a3389, 0xc9d8, 0x4bd2, {0xb6, 0xb5, 0x12, 0x4f, 0xee, 0x6c, 0xc1, 0x4d}}, CTL = {0x6c4819f3, 0xc9b7, 0x4260, {0x81, 0x27, 0xc9, 0xf5, 0xbd, 0xe7, 0xf6, 0x8c}}, NAV = {0x9adbe429, 0xf36d, 0x432b, {0x9d, 0xdc, 0xf8, 0x88, 0x1f, 0xbd, 0x76, 0xe3}}, PERM = {0x15e1c6a3, 0xc72a, 0x4df3, {0x91, 0xd7, 0xd0, 0x97, 0xfb, 0xec, 0x6b, 0xfd}}, NEWW = {0xd4c185fe, 0xc81c, 0x4989, {0x97, 0xaf, 0x2d, 0x3f, 0xa7, 0xab, 0x56, 0x51}}, FAIL = {0x79e0aea4, 0x990b, 0x42d9, {0xaa, 0x1d, 0x0f, 0xcc, 0x2e, 0x5b, 0xc7, 0xf1}};
/** Nastavení prohlížeče (ICoreWebView2EnvironmentOptions): jen čte, zápis nikdo nevolá. */
struct Opt {
    void **vt; std::wstring args, lang, ver = L"109.0.1518.46";
    static HRESULT STDMETHODCALLTYPE qi(Opt *t, REFIID r, void **o) { static const IID I = {0x2fde08a8, 0x1e9a, 0x4766, {0x8c, 0x05, 0x95, 0xa9, 0xce, 0xb9, 0xd1, 0xc5}}; if (r == I || r == IID_IUnknown) { *o = t; return S_OK; } *o = nullptr; return E_NOINTERFACE; }
    static ULONG STDMETHODCALLTYPE ref(Opt *) { return 1; }
    static HRESULT text(const std::wstring &s, LPWSTR *o) { *o = (LPWSTR) CoTaskMemAlloc((s.size() + 1) * 2); if (!*o) return E_OUTOFMEMORY; memcpy(*o, s.c_str(), (s.size() + 1) * 2); return S_OK; }
    static HRESULT STDMETHODCALLTYPE a(Opt *t, LPWSTR *o) { return text(t->args, o); }
    static HRESULT STDMETHODCALLTYPE l(Opt *t, LPWSTR *o) { return text(t->lang, o); }
    static HRESULT STDMETHODCALLTYPE v(Opt *t, LPWSTR *o) { return text(t->ver, o); }
    static HRESULT STDMETHODCALLTYPE s(Opt *, BOOL *o) { *o = FALSE; return S_OK; }
    static HRESULT STDMETHODCALLTYPE put(Opt *, void *) { return S_OK; }
    Opt() { static void *V[] = {(void *) qi, (void *) ref, (void *) ref, (void *) a, (void *) put, (void *) l, (void *) put, (void *) v, (void *) put, (void *) s, (void *) put}; vt = V; }
};
struct Win { HWND h = nullptr; void *ctl = nullptr, *web = nullptr; }; static Win hlavni, prihlaseni; static void *env = nullptr; static std::mutex qm; static std::deque<std::function<void()>> q; static bool test = false, failed = false; static std::function<void(const std::string &)> oauth; static std::function<std::string(const std::string &)> misto; static std::wstring home, org;

static fs::path zapis; inline void note(const char *t, long hr) { if (test) { std::ofstream f(zapis, std::ios::app); char b[16]; snprintf(b, sizeof b, "%08lx", (unsigned long) hr); f << t << " " << b << "\n"; } }
inline void ui(std::function<void()> f) { { std::lock_guard<std::mutex> g(qm); q.push_back(std::move(f)); } if (hlavni.h) PostMessageW(hlavni.h, WM_APP, 0, 0); }
inline void hide() { ui([] { ShowWindow(hlavni.h, SW_HIDE); }); Sleep(100); }
inline void fit(Win &w) { if (w.ctl) { RECT r; GetClientRect(w.h, &r); call(w.ctl, 6, r); } }
inline std::wstring uri(void *args, int i) { LPWSTR s = nullptr; std::wstring o; if (SUCCEEDED(call(args, i, &s)) && s) o = s; CoTaskMemFree(s); return o; }
inline void closeAuth() { Win w = prihlaseni; prihlaseni = {}; if (w.ctl) call(w.ctl, 24); drop(w.web); drop(w.ctl); if (w.h) DestroyWindow(w.h); }

inline LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b) {
    Win *w = h == hlavni.h ? &hlavni : h == prihlaseni.h ? &prihlaseni : nullptr;
    switch (m) {
        case WM_APP: while (true) { std::function<void()> f; { std::lock_guard<std::mutex> g(qm); if (q.empty()) break; f = std::move(q.front()); q.pop_front(); } f(); } return 0;
        case WM_SIZE: if (w && a != SIZE_MINIMIZED) fit(*w); return 0;   // i zmenšené okno musí dál měřit čas a posílat stav tabletu
        case WM_MOVE: if (w && w->ctl) call(w->ctl, 23); return 0;
        case WM_SETFOCUS: if (w && w->ctl) call(w->ctl, 12, 0); return 0;
        case WM_GETMINMAXINFO: { auto p = (MINMAXINFO *) b; UINT d = GetDpiForWindow(h); p->ptMinTrackSize = {MulDiv(420, d, 96), MulDiv(560, d, 96)}; return 0; }
        case WM_DPICHANGED: { auto r = (RECT *) b; SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
        case WM_POWERBROADCAST: return TRUE;
        case WM_CLOSE: if (w == &hlavni && misto) { WINDOWPLACEMENT p{}; p.length = sizeof p; if (GetWindowPlacement(h, &p)) { auto &r = p.rcNormalPosition; misto(std::to_string(r.left) + " " + std::to_string(r.top) + " " + std::to_string(r.right) + " " + std::to_string(r.bottom) + (p.showCmd == SW_SHOWMAXIMIZED ? " 1" : " 0")); } } if (w == &prihlaseni) { closeAuth(); if (oauth) oauth(""); return 0; } break;
        case WM_QUERYENDSESSION: return TRUE;
        case WM_DESTROY: if (h == hlavni.h) PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
inline HWND make(const wchar_t *t, int x, int y, int w, int h, HWND own) {
    HWND n = CreateWindowExW(0, CLS, t, WS_OVERLAPPEDWINDOW, x, y, w, h, own, nullptr, GetModuleHandleW(nullptr), nullptr); BOOL dark = TRUE; COLORREF c = BG; DwmSetWindowAttribute(n, 20, &dark, sizeof dark); DwmSetWindowAttribute(n, 35, &c, sizeof c); return n;
}
/** Vytvoří prohlížeč v okně a otevře adresu. */
inline void browser(Win &w, const std::wstring &url, bool main) {
    Win *pw = &w; HWND hw = w.h; call(env, 3, w.h, (void *) new Cb(CTL, [pw, hw, url, main](void *hr, void *ctl) -> HRESULT {
        note("okno prohlizece", (long) (INT_PTR) hr); if (FAILED((HRESULT) (INT_PTR) hr) || !ctl || pw->h != hw) { if (main) { failed = true; PostQuitMessage(2); } return S_OK; } pw->ctl = ctl; ((IUnknown *) ctl)->AddRef(); call(ctl, 25, &pw->web); void *web = pw->web, *st = nullptr; int64_t tok;
        call(web, 3, &st); if (st) { call(st, 10, (BOOL) FALSE); call(st, 12, (BOOL) test); call(st, 14, (BOOL) !main); call(st, 16, (BOOL) FALSE); call(st, 6, (BOOL) FALSE); drop(st); }
        call(web, 7, (void *) new Cb(NAV, [main](void *, void *a) -> HRESULT {
            std::wstring u = uri(a, 3); if (main) { if (u.rfind(org + L"/", 0) != 0 && u != L"about:blank") { call(a, 8, (BOOL) TRUE); BOOL g = FALSE; call(a, 4, &g); if (g && u.rfind(L"https://", 0) == 0) openUrl(U(u.c_str())); } return S_OK; }
            if (u.rfind(REDIRECT, 0) == 0) { call(a, 8, (BOOL) TRUE); std::string s = U(u.c_str()); ui([s] { closeAuth(); if (oauth) oauth(s); }); } else if (u.rfind(L"https://", 0) != 0 && u != L"about:blank") call(a, 8, (BOOL) TRUE); return S_OK; }), &tok);
        call(web, 23, (void *) new Cb(PERM, [](void *, void *a) -> HRESULT { call(a, 7, 2); return S_OK; }), &tok);
        call(web, 44, (void *) new Cb(NEWW, [main](void *s, void *a) -> HRESULT { std::wstring u = uri(a, 3); call(a, 6, (BOOL) TRUE); BOOL g = FALSE; call(a, 8, &g); if (g && u.rfind(L"https://", 0) == 0) { if (main) openUrl(U(u.c_str())); else call(s, 5, u.c_str()); } return S_OK; }), &tok);   // přihlášení přes Google otevírá nové okno, zůstane v tomhle
        if (main) call(web, 25, (void *) new Cb(FAIL, [](void *s, void *) -> HRESULT { static ULONGLONG t = 0; if (GetTickCount64() - t > 5000) { t = GetTickCount64(); call(s, 31); } return S_OK; }), &tok);   // zvuk hraje dál, stránka se jen načte znovu
        fit(*pw); call(ctl, 4, (BOOL) TRUE); call(web, 5, url.c_str()); call(ctl, 12, 0); return S_OK; }));
}
/** 0 = zavřeno uživatelem. Bez WebView2 se stránka otevře v prohlížeči a program zůstane běžet za hlášením. */
inline int run(const std::string &url, const std::string &origin, const fs::path &dir, bool zk, std::function<void(const std::string &)> oa, std::function<void(const std::string &)> &authWin, std::function<void()> &minimize, std::function<std::string(const std::string &)> place) {
    test = zk; zapis = dir / L"okno.txt"; oauth = std::move(oa); misto = place; home = W(url); org = W(origin); CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); WNDCLASSEXW c{}; c.cbSize = sizeof c; c.lpfnWndProc = proc; c.hInstance = GetModuleHandleW(nullptr); c.hIcon = LoadIconW(c.hInstance, L"IKONA"); c.hIconSm = (HICON) LoadImageW(c.hInstance, L"IKONA", IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0); c.hCursor = LoadCursorW(nullptr, IDC_ARROW); c.hbrBackground = CreateSolidBrush(BG); c.lpszClassName = CLS; RegisterClassExW(&c);
    UINT d = GetDpiForSystem(); RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0); int ww = std::min<int>(MulDiv(1280, d, 96), wa.right - wa.left), hh = std::min<int>(MulDiv(860, d, 96), wa.bottom - wa.top); hlavni.h = make(L"Aparátové studio", wa.left + (wa.right - wa.left - ww) / 2, wa.top + (wa.bottom - wa.top - hh) / 2, ww, hh, nullptr);
    { WINDOWPLACEMENT p{}; p.length = sizeof p; int v[5]; std::string s = place(""); if (sscanf(s.c_str(), "%d %d %d %d %d", v, v + 1, v + 2, v + 3, v + 4) == 5 && v[2] - v[0] > 300 && v[3] - v[1] > 300) { p.rcNormalPosition = {v[0], v[1], v[2], v[3]}; p.showCmd = v[4] ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL; RECT r = p.rcNormalPosition; if (MonitorFromRect(&r, MONITOR_DEFAULTTONULL)) SetWindowPlacement(hlavni.h, &p); } } ShowWindow(hlavni.h, IsZoomed(hlavni.h) ? SW_SHOWMAXIMIZED : SW_SHOW); UpdateWindow(hlavni.h);
    authWin = [](const std::string &u) { std::wstring w = W(u); ui([w] { closeAuth(); RECT r; GetWindowRect(hlavni.h, &r); UINT d = GetDpiForWindow(hlavni.h); int ww = MulDiv(560, d, 96), hh = MulDiv(760, d, 96); prihlaseni.h = make(L"Přihlášení", (r.left + r.right - ww) / 2, (r.top + r.bottom - hh) / 2, ww, hh, hlavni.h); ShowWindow(prihlaseni.h, SW_SHOW); browser(prihlaseni, w, false); }); }; minimize = [] { ui([] { ShowWindow(hlavni.h, SW_MINIMIZE); }); };
    // YouTube má hrát hned po výběru a stránka na pozadí nesmí usnout, čte z ní časy smyčka i nožní pedály
    static Opt opt; { wchar_t e[2048]; DWORD n = GetEnvironmentVariableW(L"STUDIO_PROHLIZEC", e, 2048); opt.args = n && test ? std::wstring(e) + L" " : L""; opt.args += L"--autoplay-policy=no-user-gesture-required --disable-background-timer-throttling --disable-renderer-backgrounding --disable-backgrounding-occluded-windows"; }
    HRESULT hr = E_FAIL; { std::error_code e; fs::create_directories(dir / L"okno", e); fs::path dll = dir / L"okno" / L"WebView2Loader.dll"; HRSRC r = FindResourceW(nullptr, L"ZAVADEC", (LPCWSTR) RT_RCDATA); std::string want, have; if (r) want.assign((const char *) LockResource(LoadResource(nullptr, r)), SizeofResource(nullptr, r)); if (!slurp(dll, have) || have != want) spill(dll, want);
        HMODULE m = LoadLibraryExW(dll.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32); typedef HRESULT(STDAPICALLTYPE * F)(PCWSTR, PCWSTR, void *, void *); note("zavadec", m ? 0 : (long) GetLastError()); auto f = m ? (F) (void *) GetProcAddress(m, "CreateCoreWebView2EnvironmentWithOptions") : nullptr;
        if (f) hr = f(nullptr, (dir / L"okno").c_str(), &opt, new Cb(ENV, [](void *h, void *e) -> HRESULT { note("prostredi", (long) (INT_PTR) h); if (FAILED((HRESULT) (INT_PTR) h) || !e) { failed = true; PostQuitMessage(2); return S_OK; } env = e; ((IUnknown *) e)->AddRef(); browser(hlavni, home, true); return S_OK; })); }
    note("spusteni", hr); if (FAILED(hr)) failed = true; MSG g; while (!failed && GetMessageW(&g, nullptr, 0, 0) > 0) { TranslateMessage(&g); DispatchMessageW(&g); }
    if (failed) { if (hlavni.h) ShowWindow(hlavni.h, SW_HIDE); openUrl(url); MessageBoxW(nullptr, L"Ve Windows chybí součást WebView2, appka proto běží v prohlížeči.\n\nTohle okno nech otevřené. Tlačítkem OK appku ukončíš.", L"Aparátové studio", MB_ICONINFORMATION); return 0; }
    return 0;
}
}

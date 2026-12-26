/* WebView2 host for WhatsAppWeb-Blood (Windows).
 * One blocking call: wv2_run opens a native window, hosts WebView2 in it, injects a script into every page,
 * and hands whatsappweb-blood: links to Windows. No callbacks into Blood; strings cross as (pointer, length).
 * WebView2.h comes from the Microsoft.Web.WebView2 NuGet package (CI puts it in third_party/webview2).
 * The loader DLL (WebView2Loader.dll) is loaded at run time from next to the program. */
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#define COBJMACROS
#include <windows.h>
#include <shellapi.h>
#include <objbase.h>
#include "WebView2.h"

typedef HRESULT (STDAPICALLTYPE *PFN_CreateEnv)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions *, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *);
typedef HRESULT (STDAPICALLTYPE *PFN_Version)(PCWSTR, LPWSTR *);

static HWND g_hwnd;
static ICoreWebView2Controller *g_ctl;
static ICoreWebView2 *g_wv;
static wchar_t g_url[1024];
static wchar_t *g_script;

static int utf8_to_wide(const uint8_t *s, size_t n, wchar_t *out, int cap) {
    if (n == 0) { out[0] = 0; return 0; }
    int k = MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, out, cap - 1);
    out[k > 0 ? k : 0] = 0;
    return k;
}

static void fit(void) {
    if (!g_ctl) return;
    RECT r; GetClientRect(g_hwnd, &r);
    ICoreWebView2Controller_put_Bounds(g_ctl, r);
}

/* ---- COM handler objects: one static instance each, reference counting is a no-op ---- */
#define HANDLER_BASICS(T) \
    static HRESULT STDMETHODCALLTYPE qi_##T(T *This, REFIID riid, void **out) { (void)riid; *out = This; return S_OK; } \
    static ULONG STDMETHODCALLTYPE addref_##T(T *This) { (void)This; return 2; } \
    static ULONG STDMETHODCALLTYPE release_##T(T *This) { (void)This; return 1; }

/* 3. script registered -> go to the page */
HANDLER_BASICS(ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler)
static HRESULT STDMETHODCALLTYPE add_done(ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler *This, HRESULT hr, LPCWSTR id) {
    (void)This; (void)hr; (void)id;
    ICoreWebView2_Navigate(g_wv, g_url);
    return S_OK;
}
static ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandlerVtbl add_vtbl = {
    qi_ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler,
    addref_ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler,
    release_ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler,
    add_done };
static ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler add_handler = { &add_vtbl };

/* menu links: whatsappweb-blood:... are cancelled here and opened through Windows (our registered link type) */
HANDLER_BASICS(ICoreWebView2NavigationStartingEventHandler)
static HRESULT STDMETHODCALLTYPE nav_start(ICoreWebView2NavigationStartingEventHandler *This, ICoreWebView2 *sender, ICoreWebView2NavigationStartingEventArgs *args) {
    (void)This; (void)sender;
    LPWSTR uri = NULL;
    if (SUCCEEDED(ICoreWebView2NavigationStartingEventArgs_get_Uri(args, &uri)) && uri) {
        if (_wcsnicmp(uri, L"whatsappweb-blood:", 18) == 0) {
            ICoreWebView2NavigationStartingEventArgs_put_Cancel(args, TRUE);
            ShellExecuteW(NULL, L"open", uri, NULL, NULL, SW_SHOWNORMAL);
        }
        CoTaskMemFree(uri);
    }
    return S_OK;
}
static ICoreWebView2NavigationStartingEventHandlerVtbl nav_vtbl = {
    qi_ICoreWebView2NavigationStartingEventHandler, addref_ICoreWebView2NavigationStartingEventHandler,
    release_ICoreWebView2NavigationStartingEventHandler, nav_start };
static ICoreWebView2NavigationStartingEventHandler nav_handler = { &nav_vtbl };

/* 2. controller ready */
HANDLER_BASICS(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler)
static HRESULT STDMETHODCALLTYPE ctl_done(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *This, HRESULT hr, ICoreWebView2Controller *ctl) {
    (void)This;
    if (FAILED(hr) || !ctl) { MessageBoxW(g_hwnd, L"WebView2 could not start (is the WebView2 Runtime installed?).", L"WhatsAppWeb-Blood", MB_ICONERROR); PostQuitMessage(2); return S_OK; }
    g_ctl = ctl;
    ICoreWebView2Controller_AddRef(ctl);
    ICoreWebView2Controller_get_CoreWebView2(ctl, &g_wv);
    fit();
    EventRegistrationToken tok;
    ICoreWebView2_add_NavigationStarting(g_wv, &nav_handler, &tok);
    ICoreWebView2_AddScriptToExecuteOnDocumentCreated(g_wv, g_script ? g_script : L"", &add_handler);
    return S_OK;
}
static ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl ctl_vtbl = {
    qi_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, addref_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,
    release_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, ctl_done };
static ICoreWebView2CreateCoreWebView2ControllerCompletedHandler ctl_handler = { &ctl_vtbl };

/* 1. environment ready */
HANDLER_BASICS(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler)
static HRESULT STDMETHODCALLTYPE env_done(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *This, HRESULT hr, ICoreWebView2Environment *env) {
    (void)This;
    if (FAILED(hr) || !env) { MessageBoxW(g_hwnd, L"WebView2 could not start (is the WebView2 Runtime installed?).", L"WhatsAppWeb-Blood", MB_ICONERROR); PostQuitMessage(2); return S_OK; }
    ICoreWebView2Environment_CreateCoreWebView2Controller(env, g_hwnd, &ctl_handler);
    return S_OK;
}
static ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandlerVtbl env_vtbl = {
    qi_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, addref_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,
    release_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, env_done };
static ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler env_handler = { &env_vtbl };

static LRESULT CALLBACK wv2_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_SIZE: fit(); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

/* 1 ready; -1 WebView2Loader.dll not found next to the program; -2 loader without the expected function;
 * -3 no WebView2 Runtime installed (or it could not be queried). */
int wv2_available(void) {
    HMODULE dll = LoadLibraryW(L"WebView2Loader.dll");
    if (!dll) return -1;
    PFN_Version v = (PFN_Version)GetProcAddress(dll, "GetAvailableCoreWebView2BrowserVersionString");
    if (!v) return -2;
    LPWSTR ver = NULL;
    HRESULT hr = v(NULL, &ver);
    int ok = SUCCEEDED(hr) && ver && ver[0];
    if (ver) CoTaskMemFree(ver);
    return ok ? 1 : -3;
}

int wv2_run(const uint8_t *title, size_t title_n, const uint8_t *icon, size_t icon_n, const uint8_t *url, size_t url_n,
            const uint8_t *data, size_t data_n, const uint8_t *script, size_t script_n) {
    wchar_t wt[256], wi[520], wd[520];
    utf8_to_wide(title, title_n, wt, 256);
    utf8_to_wide(icon, icon_n, wi, 520);
    utf8_to_wide(data, data_n, wd, 520);
    utf8_to_wide(url, url_n, g_url, 1024);
    int sc = (int)script_n + 1;
    g_script = (wchar_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(wchar_t) * (size_t)sc * 2);
    if (g_script) utf8_to_wide(script, script_n, g_script, sc * 2);

    HMODULE dll = LoadLibraryW(L"WebView2Loader.dll");
    if (!dll) return -10;
    PFN_CreateEnv create = (PFN_CreateEnv)GetProcAddress(dll, "CreateCoreWebView2EnvironmentWithOptions");
    if (!create) return -11;
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = wv2_proc;
    wc.hInstance = inst;
    wc.lpszClassName = L"WhatsAppWebBloodHost";
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hIcon = icon_n ? (HICON)LoadImageW(NULL, wi, IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE) : NULL;
    if (!RegisterClassW(&wc)) return -2;
    g_hwnd = CreateWindowExW(0, wc.lpszClassName, wt, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1000, 720, NULL, NULL, inst, NULL);
    if (!g_hwnd) return -3;
    if (wc.hIcon) { SendMessageW(g_hwnd, WM_SETICON, ICON_BIG, (LPARAM)wc.hIcon); SendMessageW(g_hwnd, WM_SETICON, ICON_SMALL, (LPARAM)wc.hIcon); }

    HRESULT hr = create(NULL, data_n ? wd : NULL, NULL, &env_handler);
    if (FAILED(hr)) return -12;
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return (int)msg.wParam;
}
#else
int wv2_available(void) { return -4; /* not Windows */ }
int wv2_run(const uint8_t *title, size_t title_n, const uint8_t *icon, size_t icon_n, const uint8_t *url, size_t url_n,
            const uint8_t *data, size_t data_n, const uint8_t *script, size_t script_n) {
    (void)title; (void)title_n; (void)icon; (void)icon_n; (void)url; (void)url_n; (void)data; (void)data_n; (void)script; (void)script_n;
    return -1; /* Windows only */
}
#endif

/* WebView2 host for WhatsAppWeb-Blood (Windows).
 * One blocking call, wv2_run: a native main window hosting WebView2, a script injected into every page, our own
 * window for calls (frameless, always on top, slides to the screen edge), menu links handed to Windows.
 * No callbacks into Blood; strings cross as (pointer, length). Header: Microsoft.Web.WebView2 NuGet package (CI puts
 * it, and wv2_iids.h made by tools/gen_iids.py, in third_party/webview2). WebView2Loader.dll is loaded at run time. */
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#define COBJMACROS
#include <windows.h>
#include <shellapi.h>
#include <objbase.h>
#include <stdio.h>
#include "WebView2.h"
#include "wv2_iids.h"

typedef HRESULT (STDAPICALLTYPE *PFN_CreateEnv)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions *, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *);
typedef HRESULT (STDAPICALLTYPE *PFN_Version)(PCWSTR, LPWSTR *);

static HINSTANCE g_inst;
static HWND g_hwnd;
static ICoreWebView2Environment *g_env;
static ICoreWebView2Controller *g_ctl;
static ICoreWebView2 *g_wv;
static wchar_t g_url[1024];
static wchar_t g_dir[520];     /* settings folder: calltop.txt, callframe.txt, calldock.txt */
static wchar_t *g_script;
static HICON g_icon;
HRESULT STDAPICALLTYPE SetCurrentProcessExplicitAppUserModelID(PCWSTR);

static int utf8_to_wide(const uint8_t *s, size_t n, wchar_t *out, int cap) {
    if (n == 0) { out[0] = 0; return 0; }
    int k = MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, out, cap - 1);
    out[k > 0 ? k : 0] = 0;
    return k;
}

static int read_flag(const wchar_t *name, int def) {
    wchar_t path[600];
    _snwprintf(path, 600, L"%ls\\%ls", g_dir, name);
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return def;
    char b[8]; DWORD n = 0;
    ReadFile(f, b, sizeof b, &n, NULL);
    CloseHandle(f);
    return n == 0 ? def : (b[0] != '0');
}

#define HANDLER_BASICS(T) \
    static HRESULT STDMETHODCALLTYPE qi_##T(T *This, REFIID riid, void **out) { (void)riid; *out = This; return S_OK; } \
    static ULONG STDMETHODCALLTYPE addref_##T(T *This) { (void)This; return 2; } \
    static ULONG STDMETHODCALLTYPE release_##T(T *This) { (void)This; return 1; }

static void tune(ICoreWebView2 *wv, int native_drag) {
    ICoreWebView2Settings *st = NULL;
    if (SUCCEEDED(ICoreWebView2_get_Settings(wv, &st)) && st) {
        ICoreWebView2Settings_put_IsStatusBarEnabled(st, FALSE);
        if (native_drag) {
            ICoreWebView2Settings9 *s9 = NULL;
            if (SUCCEEDED(ICoreWebView2Settings_QueryInterface(st, &WV2_IID_Settings9, (void **)&s9)) && s9) {
                ICoreWebView2Settings9_put_IsNonClientRegionSupportEnabled(s9, TRUE);
            }
        }
    }
}

static ICoreWebView2NavigationStartingEventHandler nav_handler;   /* defined below; menu links in the call window too */

/* ---------------- call window ---------------- */
typedef struct Pop {
    HWND hwnd;
    ICoreWebView2Controller *ctl;
    ICoreWebView2 *wv;
    ICoreWebView2Deferral *def;
    ICoreWebView2NewWindowRequestedEventArgs *args;
    int top, frameless, dock, ticks, side, out_x, expanded, away, hover, leave;
    void *ctl_handler, *close_handler;
} Pop;

typedef struct { ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl *lpVtbl; Pop *p; } PopCtl;
typedef struct { ICoreWebView2WindowCloseRequestedEventHandlerVtbl *lpVtbl; Pop *p; } PopClose;

#define CALL_FRAMELESS (WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_SYSMENU)
#define CALL_FRAMED (WS_OVERLAPPEDWINDOW)

static void pop_fit(Pop *p) {
    if (!p->ctl) return;
    RECT r; GetClientRect(p->hwnd, &r);
    ICoreWebView2Controller_put_Bounds(p->ctl, r);
}

static void pop_apply_flags(Pop *p) {
    int top = read_flag(L"calltop.txt", 1), fl = read_flag(L"callframe.txt", 1), dock = read_flag(L"calldock.txt", 0);
    if (top != p->top) {
        SetWindowPos(p->hwnd, top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        p->top = top;
    }
    if (fl != p->frameless) {
        SetWindowLongPtrW(p->hwnd, GWL_STYLE, (fl ? CALL_FRAMELESS : CALL_FRAMED) | WS_VISIBLE);
        SetWindowPos(p->hwnd, NULL, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        p->frameless = fl;
        pop_fit(p);
    }
    p->dock = dock;
}

/* Slide to the nearest screen edge after the mouse has been away for a while; slide out when the mouse reaches the strip that
 * stays visible, tuck back after it has left (with margins, so it does not flicker). Dragging the window never triggers it. */
static void pop_move(Pop *p, const RECT *r, int target) {
    if (r->left == target) return;
    int step = (target - r->left) / 4;
    if (step == 0) step = (target > r->left) ? 1 : -1;
    SetWindowPos(p->hwnd, NULL, r->left + step, r->top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
}

static void pop_dock(Pop *p) {
    RECT r; GetWindowRect(p->hwnd, &r);
    POINT c; GetCursorPos(&c);
    HMONITOR mon = MonitorFromWindow(p->hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi; mi.cbSize = sizeof mi; GetMonitorInfoW(mon, &mi);
    int w = r.right - r.left, down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    RECT big = r; InflateRect(&big, 30, 30);
    int inside = PtInRect(&r, c) ? 1 : 0, near_ = PtInRect(&big, c) ? 1 : 0;
    if (!p->dock) {                       /* switched off: come back out and stay */
        if (p->side) { pop_move(p, &r, p->out_x); if (r.left == p->out_x) { p->side = 0; p->expanded = 0; } }
        return;
    }
    if (!p->side) {                       /* normal position */
        if (inside || down || near_) { p->away = 0; return; }
        if (++p->away < 25) return;       /* about one second away from the window */
        p->out_x = r.left;
        p->side = ((r.left + r.right) / 2 >= (mi.rcWork.left + mi.rcWork.right) / 2) ? 1 : 2;
        p->expanded = 0; p->hover = 0; p->leave = 0;
    }
    int docked_x = (p->side == 1) ? mi.rcWork.right - 12 : mi.rcWork.left - w + 12;
    if (!p->expanded) {                   /* tucked in: wait for the mouse on the visible strip */
        if (inside && !down) { if (++p->hover >= 4) { p->expanded = 1; p->leave = 0; } } else p->hover = 0;
        pop_move(p, &r, docked_x);
    } else {                              /* out: follow a drag, tuck in after the mouse has left */
        if (down && inside) { p->out_x = r.left; p->leave = 0; return; }
        if (near_) p->leave = 0; else if (++p->leave >= 20) { p->expanded = 0; p->hover = 0; return; }
        pop_move(p, &r, p->out_x);
    }
}

static LRESULT CALLBACK call_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Pop *p = (Pop *)GetWindowLongPtrW(h, GWLP_USERDATA);
    switch (m) {
    case WM_SIZE: if (p) pop_fit(p); return 0;
    case WM_TIMER:
        if (p) {
            if (++p->ticks % 25 == 0) pop_apply_flags(p);
            pop_dock(p);
        }
        return 0;
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_DESTROY:
        KillTimer(h, 1);
        if (p && p->ctl) { ICoreWebView2Controller_Close(p->ctl); p->ctl = NULL; }
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

HANDLER_BASICS(ICoreWebView2WindowCloseRequestedEventHandler)
static HRESULT STDMETHODCALLTYPE pop_close(ICoreWebView2WindowCloseRequestedEventHandler *This, ICoreWebView2 *sender, IUnknown *args) {
    (void)sender; (void)args;
    Pop *p = ((PopClose *)This)->p;
    if (p && p->hwnd) PostMessageW(p->hwnd, WM_CLOSE, 0, 0);
    return S_OK;
}
static ICoreWebView2WindowCloseRequestedEventHandlerVtbl pop_close_vtbl = {
    qi_ICoreWebView2WindowCloseRequestedEventHandler, addref_ICoreWebView2WindowCloseRequestedEventHandler,
    release_ICoreWebView2WindowCloseRequestedEventHandler, pop_close };

HANDLER_BASICS(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler)
static HRESULT STDMETHODCALLTYPE pop_ctl_done(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *This, HRESULT hr, ICoreWebView2Controller *ctl) {
    Pop *p = ((PopCtl *)This)->p;
    if (FAILED(hr) || !ctl) { ICoreWebView2Deferral_Complete(p->def); DestroyWindow(p->hwnd); return S_OK; }
    p->ctl = ctl;
    ICoreWebView2Controller_AddRef(ctl);
    ICoreWebView2Controller_get_CoreWebView2(ctl, &p->wv);
    pop_fit(p);
    tune(p->wv, 1);
    EventRegistrationToken tok;
    PopClose *pc = (PopClose *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(PopClose));
    pc->lpVtbl = &pop_close_vtbl; pc->p = p;
    ICoreWebView2_add_WindowCloseRequested(p->wv, (ICoreWebView2WindowCloseRequestedEventHandler *)pc, &tok);
    ICoreWebView2_add_NavigationStarting(p->wv, &nav_handler, &tok);
    ICoreWebView2_AddScriptToExecuteOnDocumentCreated(p->wv, g_script ? g_script : L"", NULL);
    ICoreWebView2NewWindowRequestedEventArgs_put_NewWindow(p->args, p->wv);
    ICoreWebView2Deferral_Complete(p->def);
    ICoreWebView2NewWindowRequestedEventArgs_Release(p->args);
    SetTimer(p->hwnd, 1, 40, NULL);
    return S_OK;
}
static ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl pop_ctl_vtbl = {
    qi_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, addref_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,
    release_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, pop_ctl_done };

/* the page opened a window (a call): host it in our own window */
HANDLER_BASICS(ICoreWebView2NewWindowRequestedEventHandler)
static HRESULT STDMETHODCALLTYPE new_window(ICoreWebView2NewWindowRequestedEventHandler *This, ICoreWebView2 *sender, ICoreWebView2NewWindowRequestedEventArgs *args) {
    (void)This; (void)sender;
    Pop *p = (Pop *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(Pop));
    p->args = args;
    ICoreWebView2NewWindowRequestedEventArgs_AddRef(args);
    ICoreWebView2NewWindowRequestedEventArgs_GetDeferral(args, &p->def);
    p->top = read_flag(L"calltop.txt", 1);
    p->frameless = read_flag(L"callframe.txt", 1);
    p->dock = read_flag(L"calldock.txt", 0);
    HMONITOR mon = MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi; mi.cbSize = sizeof mi; GetMonitorInfoW(mon, &mi);
    int w = 480, h = 700, x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - w) / 2, y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - h) / 2;
    p->hwnd = CreateWindowExW(p->top ? WS_EX_TOPMOST : 0, L"WhatsAppWebBloodCall", L"WhatsApp call",
                              (p->frameless ? CALL_FRAMELESS : CALL_FRAMED) | WS_VISIBLE, x, y, w, h, NULL, NULL, g_inst, NULL);
    if (!p->hwnd) { ICoreWebView2Deferral_Complete(p->def); return S_OK; }
    SetWindowLongPtrW(p->hwnd, GWLP_USERDATA, (LONG_PTR)p);
    if (g_icon) { SendMessageW(p->hwnd, WM_SETICON, ICON_BIG, (LPARAM)g_icon); SendMessageW(p->hwnd, WM_SETICON, ICON_SMALL, (LPARAM)g_icon); }
    PopCtl *pc = (PopCtl *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(PopCtl));
    pc->lpVtbl = &pop_ctl_vtbl; pc->p = p;
    ICoreWebView2NewWindowRequestedEventArgs_put_Handled(args, TRUE);
    ICoreWebView2Environment_CreateCoreWebView2Controller(g_env, p->hwnd, (ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *)pc);
    return S_OK;
}
static ICoreWebView2NewWindowRequestedEventHandlerVtbl nw_vtbl = {
    qi_ICoreWebView2NewWindowRequestedEventHandler, addref_ICoreWebView2NewWindowRequestedEventHandler,
    release_ICoreWebView2NewWindowRequestedEventHandler, new_window };
static ICoreWebView2NewWindowRequestedEventHandler nw_handler = { &nw_vtbl };

/* camera, microphone, notifications: allowed without asking each time */
HANDLER_BASICS(ICoreWebView2PermissionRequestedEventHandler)
static HRESULT STDMETHODCALLTYPE perm_req(ICoreWebView2PermissionRequestedEventHandler *This, ICoreWebView2 *sender, ICoreWebView2PermissionRequestedEventArgs *args) {
    (void)This; (void)sender;
    ICoreWebView2PermissionRequestedEventArgs_put_State(args, COREWEBVIEW2_PERMISSION_STATE_ALLOW);
    return S_OK;
}
static ICoreWebView2PermissionRequestedEventHandlerVtbl perm_vtbl = {
    qi_ICoreWebView2PermissionRequestedEventHandler, addref_ICoreWebView2PermissionRequestedEventHandler,
    release_ICoreWebView2PermissionRequestedEventHandler, perm_req };
static ICoreWebView2PermissionRequestedEventHandler perm_handler = { &perm_vtbl };

/* ---------------- main window ---------------- */
static void fit(void) {
    if (!g_ctl) return;
    RECT r; GetClientRect(g_hwnd, &r);
    ICoreWebView2Controller_put_Bounds(g_ctl, r);
}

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

static ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl ctl_vtbl;
static ICoreWebView2CreateCoreWebView2ControllerCompletedHandler ctl_handler = { &ctl_vtbl };
static HRESULT STDMETHODCALLTYPE ctl_done(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *This, HRESULT hr, ICoreWebView2Controller *ctl) {
    (void)This;
    if (FAILED(hr) || !ctl) { MessageBoxW(g_hwnd, L"WebView2 could not start (is the WebView2 Runtime installed?).", L"WhatsAppWeb-Blood", MB_ICONERROR); PostQuitMessage(2); return S_OK; }
    g_ctl = ctl;
    ICoreWebView2Controller_AddRef(ctl);
    ICoreWebView2Controller_get_CoreWebView2(ctl, &g_wv);
    fit();
    tune(g_wv, 0);
    EventRegistrationToken tok;
    ICoreWebView2_add_NavigationStarting(g_wv, &nav_handler, &tok);
    ICoreWebView2_add_NewWindowRequested(g_wv, &nw_handler, &tok);
    ICoreWebView2_add_PermissionRequested(g_wv, &perm_handler, &tok);
    ICoreWebView2_AddScriptToExecuteOnDocumentCreated(g_wv, g_script ? g_script : L"", &add_handler);
    return S_OK;
}
static ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl ctl_vtbl = {
    qi_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, addref_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,
    release_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, ctl_done };

HANDLER_BASICS(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler)
static HRESULT STDMETHODCALLTYPE env_done(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *This, HRESULT hr, ICoreWebView2Environment *env) {
    (void)This;
    if (FAILED(hr) || !env) { MessageBoxW(g_hwnd, L"WebView2 could not start (is the WebView2 Runtime installed?).", L"WhatsAppWeb-Blood", MB_ICONERROR); PostQuitMessage(2); return S_OK; }
    g_env = env;
    ICoreWebView2Environment_AddRef(env);
    ICoreWebView2Environment_CreateCoreWebView2Controller(env, g_hwnd, &ctl_handler);
    return S_OK;
}
static ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandlerVtbl env_vtbl = {
    qi_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, addref_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,
    release_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, env_done };
static ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler env_handler = { &env_vtbl };

static void mem_level(int low) {
    if (!g_wv) return;
    ICoreWebView2_19 *w19 = NULL;
    if (SUCCEEDED(ICoreWebView2_QueryInterface(g_wv, &WV2_IID_WebView19, (void **)&w19)) && w19) {
        ICoreWebView2_19_put_MemoryUsageTargetLevel(w19, low ? COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_LOW : COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_NORMAL);
        ICoreWebView2_19_Release(w19);
    }
}

static LRESULT CALLBACK wv2_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_SIZE: mem_level(w == SIZE_MINIMIZED); fit(); return 0;
    case WM_ACTIVATE: mem_level(LOWORD(w) == WA_INACTIVE && IsIconic(h)); break;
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
            const uint8_t *data, size_t data_n, const uint8_t *script, size_t script_n, const uint8_t *settings, size_t settings_n) {
    wchar_t wt[256], wi[520], wd[520];
    utf8_to_wide(title, title_n, wt, 256);
    utf8_to_wide(icon, icon_n, wi, 520);
    utf8_to_wide(data, data_n, wd, 520);
    utf8_to_wide(settings, settings_n, g_dir, 520);
    utf8_to_wide(url, url_n, g_url, 1024);
    int sc = (int)script_n + 1;
    g_script = (wchar_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(wchar_t) * (size_t)sc * 2);
    if (g_script) utf8_to_wide(script, script_n, g_script, sc * 2);
    FreeConsole(); /* this program is started with a console of its own; the window needs none */

    HMODULE dll = LoadLibraryW(L"WebView2Loader.dll");
    if (!dll) return -10;
    PFN_CreateEnv create = (PFN_CreateEnv)GetProcAddress(dll, "CreateCoreWebView2EnvironmentWithOptions");
    if (!create) return -11;
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    g_inst = GetModuleHandleW(NULL);
    SetCurrentProcessExplicitAppUserModelID(L"Ada9digit.WhatsAppWebBlood");
    g_icon = (HICON)LoadImageW(g_inst, MAKEINTRESOURCEW(1), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE);   /* embedded in the program */
    if (!g_icon && icon_n) g_icon = (HICON)LoadImageW(NULL, wi, IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE);
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = wv2_proc;
    wc.hInstance = g_inst;
    wc.lpszClassName = L"WhatsAppWebBloodHost";
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hIcon = g_icon;
    if (!RegisterClassW(&wc)) return -2;
    WNDCLASSW cc = {0};
    cc.lpfnWndProc = call_proc;
    cc.hInstance = g_inst;
    cc.lpszClassName = L"WhatsAppWebBloodCall";
    cc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    cc.hIcon = g_icon;
    cc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    if (!RegisterClassW(&cc)) return -2;
    g_hwnd = CreateWindowExW(0, wc.lpszClassName, wt, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1000, 720, NULL, NULL, g_inst, NULL);
    if (!g_hwnd) return -3;
    if (g_icon) { SendMessageW(g_hwnd, WM_SETICON, ICON_BIG, (LPARAM)g_icon); SendMessageW(g_hwnd, WM_SETICON, ICON_SMALL, (LPARAM)g_icon); }

    SetEnvironmentVariableW(L"WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS",
        L"--disable-features=msSmartScreenProtection,Translate,msEdgeShoppingUI,msEdgeSpeedreader --disable-background-networking --disable-component-update");
    HRESULT hr = create(NULL, data_n ? wd : NULL, NULL, &env_handler);
    if (FAILED(hr)) return -12;
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return (int)msg.wParam;
}
#else
int wv2_available(void) { return -4; /* not Windows */ }
int wv2_run(const uint8_t *title, size_t title_n, const uint8_t *icon, size_t icon_n, const uint8_t *url, size_t url_n,
            const uint8_t *data, size_t data_n, const uint8_t *script, size_t script_n, const uint8_t *settings, size_t settings_n) {
    (void)title; (void)title_n; (void)icon; (void)icon_n; (void)url; (void)url_n; (void)data; (void)data_n;
    (void)script; (void)script_n; (void)settings; (void)settings_n;
    return -1; /* Windows only */
}
#endif

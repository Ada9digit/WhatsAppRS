/* WebView2 host for WhatsAppWeb-Blood (Windows). Step 1: a native window and message loop, no web view yet.
 * Everything crosses the Blood boundary as plain byte slices (pointer, length); no callbacks into Blood. */
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static LRESULT CALLBACK wv2_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static int utf8_to_wide(const uint8_t *s, size_t n, wchar_t *out, int cap) {
    if (n == 0) { out[0] = 0; return 0; }
    int k = MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, out, cap - 1);
    out[k > 0 ? k : 0] = 0;
    return k;
}

int wv2_run(const uint8_t *title, size_t title_n, const uint8_t *icon, size_t icon_n) {
    wchar_t wt[256], wi[520];
    utf8_to_wide(title, title_n, wt, 256);
    utf8_to_wide(icon, icon_n, wi, 520);
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = wv2_proc;
    wc.hInstance = inst;
    wc.lpszClassName = L"WhatsAppWebBloodHost";
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hIcon = icon_n ? (HICON)LoadImageW(NULL, wi, IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE) : NULL;
    if (!RegisterClassW(&wc)) return -2;
    HWND h = CreateWindowExW(0, wc.lpszClassName, wt, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1000, 720, NULL, NULL, inst, NULL);
    if (!h) return -3;
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
#else
int wv2_run(const uint8_t *title, size_t title_n, const uint8_t *icon, size_t icon_n) {
    (void)title; (void)title_n; (void)icon; (void)icon_n;
    return -1; /* Windows only */
}
#endif

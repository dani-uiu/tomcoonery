// The burrow's window on Windows. den.c draws it; this only shows the picture
// and passes the mouse and keyboard back in art pixels.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include "../den.h"
#include "../plat.h"
#include "win.h"

static HWND win; static HDC dc; static HBITMAP bmp; static u32 *bits;
static int k = 3, bw, bh;                                // screen pixels per art pixel, bitmap size
static POINT drag_from; static RECT win_from; static bool dragging;
static HINSTANCE hinst;

static int key_of(WPARAM wp) {
    switch (wp) {
    case VK_ESCAPE: return KEY_ESC; case VK_TAB: return KEY_TAB; case VK_LEFT: return KEY_LEFT; case VK_RIGHT: return KEY_RIGHT;
    case VK_UP: return KEY_UP; case VK_DOWN: return KEY_DOWN; case VK_RETURN: return KEY_ENTER; case VK_SPACE: return KEY_SPACE;
    }
    return KEY_OTHER;
}

static LRESULT CALLBACK den_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    float x = GET_X_LPARAM(lp) / (float)k, y = GET_Y_LPARAM(lp) / (float)k;
    switch (m) {
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT te = { sizeof te, TME_LEAVE, h, 0 }; TrackMouseEvent(&te);
        if (dragging) {
            POINT p; GetCursorPos(&p);
            SetWindowPos(h, 0, win_from.left + p.x - drag_from.x, win_from.top + p.y - drag_from.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
        den_mouse_move(x, y);
        return 0;
    }
    case WM_MOUSELEAVE: den_mouse_leave(); return 0;
    case WM_LBUTTONDOWN:
        SetCapture(h);
        den_mouse_down(x, y);
        if ((dragging = den_dragging_window())) { GetCursorPos(&drag_from); GetWindowRect(h, &win_from); }
        return 0;
    case WM_LBUTTONUP:
        ReleaseCapture(); dragging = false;
        den_mouse_up(x, y);
        return 0;
    case WM_CHAR: den_char((unsigned)wp); return 0;
    case WM_KEYDOWN: den_key(key_of(wp), GetKeyState(VK_SHIFT) < 0); return 0;
    case WM_SETCURSOR: SetCursor(LoadCursor(0, den_hand_cursor() ? IDC_HAND : IDC_ARROW)); return TRUE;
    case WM_CLOSE: den_close(); return 0;
    case WM_DPICHANGED: return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

void den_win_init(HINSTANCE inst) {
    hinst = inst;
    WNDCLASSW wc = { .lpfnWndProc = den_proc, .hInstance = inst, .lpszClassName = L"TomcooneryBurrow", .hCursor = LoadCursor(0, IDC_ARROW),
                     .hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)) };
    RegisterClassW(&wc);
    den_init();
}
bool den_owns(HWND h) { return h && h == win; }

void den_plat_open(int W, int H, const char *title) {
    POINT c; GetCursorPos(&c);
    HMONITOR mon = MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { sizeof mi }; GetMonitorInfoW(mon, &mi);
    RECT wa = mi.rcWork; int ww = wa.right - wa.left, wh = wa.bottom - wa.top;
    k = 1; while ((k + 1) * W <= ww * 9 / 10 && (k + 1) * H <= wh * 9 / 10) k++;
    int w = W * k, h = H * k;
    wchar_t t[80]; MultiByteToWideChar(CP_UTF8, 0, title, -1, t, 80);
    win = CreateWindowExW(WS_EX_LAYERED | WS_EX_APPWINDOW, L"TomcooneryBurrow", t, WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX,
                          wa.left + (ww - w) / 2, wa.top + (wh - h) / 2, w, h, 0, 0, hinst, 0);
    dc = CreateCompatibleDC(0);
    BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }, { { 0 } } };
    bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&bits, 0, 0);
    SelectObject(dc, bmp); bw = w; bh = h;
    dragging = false;
}
void den_plat_present(const u32 *px, int W, int H) {
    int w = W * k, h = H * k;
    if (!win || w > bw || h > bh) return;
    for (int y = 0; y < h; y++) {
        const u32 *src = px + (y / k) * W; u32 *dst = bits + y * bw;
        for (int x = 0; x < w; x++) dst[x] = src[x / k];
    }
    RECT r; GetWindowRect(win, &r);
    POINT at = { r.left, r.top }, zero = { 0, 0 }; SIZE sz = { w, h };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(win, 0, &at, &sz, dc, &zero, 0, &bf, ULW_ALPHA);
}
void den_plat_show(void) { ShowWindow(win, SW_SHOW); SetForegroundWindow(win); }
void den_plat_raise(void) { if (win) SetForegroundWindow(win); }
void den_plat_close(void) {
    if (!win) return;
    DestroyWindow(win); win = 0;
    if (bmp) { DeleteObject(bmp); bmp = 0; }
    if (dc) { DeleteDC(dc); dc = 0; }
}
void den_plat_cursor(float *x, float *y) {
    POINT p; GetCursorPos(&p); ScreenToClient(win, &p);
    *x = p.x / (float)k; *y = p.y / (float)k;
}

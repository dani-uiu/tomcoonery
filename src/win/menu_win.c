// The right-click card's window on Windows. menu.c draws it; this shows the
// picture and passes the mouse and keyboard back in art pixels.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellscalingapi.h>
#include <math.h>
#include "../menu.h"
#include "../plat.h"
#include "win.h"

static HWND win; static HDC dc; static HBITMAP bmp; static u32 *bits; static int bw, bh;
static int k = 2, wx, wy;

static int key_of(WPARAM wp) {
    switch (wp) {
    case VK_ESCAPE: return KEY_ESC; case VK_TAB: return KEY_TAB; case VK_LEFT: return KEY_LEFT; case VK_RIGHT: return KEY_RIGHT;
    case VK_UP: return KEY_UP; case VK_DOWN: return KEY_DOWN; case VK_RETURN: return KEY_ENTER; case VK_SPACE: return KEY_SPACE;
    }
    return KEY_OTHER;
}

static LRESULT CALLBACK menu_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    int x = GET_X_LPARAM(lp) / k, y = GET_Y_LPARAM(lp) / k;
    switch (m) {
    case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE) menu_close(); return 0;
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT te = { sizeof te, TME_LEAVE, h, 0 }; TrackMouseEvent(&te);
        menu_mouse_move(x, y);
        return 0;
    }
    case WM_MOUSELEAVE: menu_mouse_leave(); return 0;
    case WM_LBUTTONUP: case WM_RBUTTONUP: menu_click(x, y); return 0;
    case WM_KEYDOWN: menu_key(key_of(wp), GetKeyState(VK_SHIFT) < 0); return 0;
    case WM_SETCURSOR: SetCursor(LoadCursor(0, menu_hand_cursor() ? IDC_HAND : IDC_ARROW)); return TRUE;
    }
    return DefWindowProcW(h, m, wp, lp);
}

void menu_win_init(HINSTANCE inst) {
    WNDCLASSW wc = { .lpfnWndProc = menu_proc, .hInstance = inst, .lpszClassName = L"TomcooneryMenu", .hCursor = LoadCursor(0, IDC_ARROW) };
    RegisterClassW(&wc);
    win = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, wc.lpszClassName, L"", WS_POPUP, 0, 0, 1, 1, 0, 0, inst, 0);
    dc = CreateCompatibleDC(0);
    menu_init();
}
bool menu_owns(HWND h) { return h && h == win; }
bool menu_plat_visible(void) { return IsWindowVisible(win); }
bool menu_plat_focused(void) { return GetForegroundWindow() == win; }
void menu_plat_hide(void) { ShowWindow(win, SW_HIDE); }
void menu_plat_show(void) { ShowWindow(win, SW_SHOW); SetForegroundWindow(win); SetFocus(win); }

void menu_plat_place(int x, int y, int W, int H, int TOP) {
    POINT pt = { x, y }; UINT dx = 96, dy = 96;
    HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
    GetDpiForMonitor(mon, MDT_EFFECTIVE_DPI, &dx, &dy);
    k = (int)lroundf(2 * dx / 96.f); if (k < 2) k = 2;
    int w = W * k, h = H * k;
    if (w > bw || h > bh || !bmp) {
        if (bmp) DeleteObject(bmp);
        BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }, { { 0 } } };
        bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&bits, 0, 0);
        SelectObject(dc, bmp); bw = w; bh = h;
    }
    MONITORINFO mo = { sizeof mo }; GetMonitorInfoW(mon, &mo); RECT wa = mo.rcWork;
    wx = x + 2; wy = y - TOP * k + 2;                               // the card's corner sits at the pointer
    if (wx + w > wa.right) wx = x - w + 2 * k;
    if (wy + h > wa.bottom) wy = y - h;
    if (wx < wa.left) wx = wa.left;
    if (wy < wa.top) wy = wa.top;
}

void menu_plat_present(const u32 *px, int W, int H) {
    int w = W * k, h = H * k;
    for (int y = 0; y < h; y++) {
        const u32 *src = px + (y / k) * W;
        u32 *dst = bits + y * bw;
        for (int x = 0; x < w; x++) dst[x] = src[x / k];      // colours are opaque, the shadow is black: both premultiplied already
    }
    POINT at = { wx, wy }, zero = { 0, 0 }; SIZE sz = { w, h };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(win, 0, &at, &sz, dc, &zero, 0, &bf, ULW_ALPHA);
}

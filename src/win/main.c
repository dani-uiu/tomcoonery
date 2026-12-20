// Tomcoonery: a raccoon who lives on top of your windows.
// This file is the Windows side: it looks at the desktop, hands the raccoon a
// picture of it, and shows what he draws in small click-through windows.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <shellscalingapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../pet.h"
#include "../sky.h"
#include "../sound.h"
#include "../save.h"
#include "../words.h"
#include "../den.h"
#include "../menu.h"
#include "win.h"

#define WM_TRAY (WM_APP + 1)
#define WM_SHOW_DEN (WM_APP + 2)

static HINSTANCE inst;
static HWND msg_win;
static World world;
static Pet pet, twin;
static bool twin_on, running = true, paused, grabbing, pressed;
static POINT press_at; static DWORD press_ms;
static struct { float x, y; double t; } trail[8]; static int trail_n;
static float quit_t = -1;

// ---- layered windows ------------------------------------------------------

typedef struct { HWND hwnd; HDC dc; HBITMAP bmp; u32 *bits; int w, h; bool shown; Box b; float ax; int S, dir; } Layer;
static Layer pet_layer, twin_layer, snack_layer;

static void layer_show(Layer *l, const Canvas *c, Box b, int S, int sx, int sy) {
    int w = (b.x1 - b.x0) * S, h = (b.y1 - b.y0) * S;
    if (w <= 0 || h <= 0) return;
    if (w > l->w || h > l->h || !l->bmp) {
        if (l->bmp) DeleteObject(l->bmp);
        BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }, { { 0 } } };
        l->bmp = CreateDIBSection(l->dc, &bi, DIB_RGB_COLORS, (void **)&l->bits, 0, 0);
        SelectObject(l->dc, l->bmp);
        l->w = w; l->h = h;
    }
    for (int y = 0; y < h; y++) {
        const u32 *src = c->px + (b.y0 + y / S) * c->w + b.x0;
        u32 *dst = l->bits + y * l->w;
        for (int x = 0; x < w; x++) dst[x] = src[x / S];   // alpha is 0 or 255, so this is already premultiplied
    }
    POINT at = { sx, sy }, zero = { 0, 0 }; SIZE sz = { w, h };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(l->hwnd, 0, &at, &sz, l->dc, &zero, 0, &bf, ULW_ALPHA);
    if (!l->shown) { ShowWindow(l->hwnd, SW_SHOWNOACTIVATE); l->shown = true; }
}
static void layer_hide(Layer *l) { if (l->shown) { ShowWindow(l->hwnd, SW_HIDE); l->shown = false; } }
static void layer_init(Layer *l, WNDPROC proc) {
    static int n;
    wchar_t cls[32]; swprintf(cls, 32, L"TomcooneryLayer%d", n++);
    WNDCLASSW wc = { .lpfnWndProc = proc, .hInstance = inst, .lpszClassName = cls, .hCursor = LoadCursor(0, IDC_HAND) };
    RegisterClassW(&wc);
    l->hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, cls, L"", WS_POPUP, 0, 0, 1, 1, 0, 0, inst, 0);
    l->dc = CreateCompatibleDC(0);
}

// ---- snow ----------------------------------------------------------------
// One click-through window over each screen, just under his. Colour-keyed, so
// only the parts that change get painted again.

#define SKY_KEY 0x00FF00FFu
typedef struct { HWND hwnd; Area m; int S, w, h; u32 *art, *was; bool shown; } SkyWin;
static SkyWin sky_win[8]; static int sky_n;
static float mon_under[8];                             // how far the taskbar reaches below each work area, so snow can sit on it

static LRESULT CALLBACK sky_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        SkyWin *s = (SkyWin *)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (s && s->art) {
            BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), s->w, -s->h, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }, { { 0 } } };
            SetStretchBltMode(dc, COLORONCOLOR);
            int x0 = ps.rcPaint.left / s->S, y0 = ps.rcPaint.top / s->S;
            int x1 = (ps.rcPaint.right + s->S - 1) / s->S, y1 = (ps.rcPaint.bottom + s->S - 1) / s->S;
            if (x1 > s->w) x1 = s->w;
            if (y1 > s->h) y1 = s->h;
            // a bottom-up source rectangle, because StretchDIBits counts rows from the bottom even for top-down bitmaps
            StretchDIBits(dc, x0 * s->S, y0 * s->S, (x1 - x0) * s->S, (y1 - y0) * s->S, x0, s->h - y1, x1 - x0, y1 - y0, s->art, &bi, DIB_RGB_COLORS, SRCCOPY);
        }
        EndPaint(h, &ps);
        return 0;
    }
    if (m == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(h, m, wp, lp);
}
static void sky_hide(void) { for (int i = 0; i < sky_n; i++) if (sky_win[i].shown) { ShowWindow(sky_win[i].hwnd, SW_HIDE); sky_win[i].shown = false; } }
static void sky_show(int S) {
    static bool registered;
    if (!registered) {
        registered = true;
        WNDCLASSW wc = { .lpfnWndProc = sky_proc, .hInstance = inst, .lpszClassName = L"TomcoonerySky", .hbrBackground = CreateSolidBrush(SKY_KEY) };
        RegisterClassW(&wc);
    }
    for (int i = 0; i < world.mons; i++) {
        SkyWin *s = &sky_win[i]; Area m = world.mon[i];
        if (i >= sky_n) {
            s->hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                      L"TomcoonerySky", L"", WS_POPUP, 0, 0, 1, 1, 0, 0, inst, 0);
            SetLayeredWindowAttributes(s->hwnd, SKY_KEY, 0, LWA_COLORKEY);
            SetWindowLongPtrW(s->hwnd, GWLP_USERDATA, (LONG_PTR)s);
            sky_n = i + 1;
        }
        float under = fminf(mon_under[i], 8.f * S);
        int w = (int)ceilf((m.x1 - m.x0) / S), h = (int)ceilf((m.y1 + under - m.y0) / S);
        if (memcmp(&m, &s->m, sizeof m) || S != s->S || h != s->h || !s->art) {
            free(s->art); free(s->was);
            s->m = m; s->S = S; s->w = w; s->h = h;
            s->art = malloc((size_t)w * h * 4); s->was = calloc((size_t)w * h, 4);
            SetWindowPos(s->hwnd, pet_layer.hwnd, (int)m.x0, (int)m.y0, (int)(m.x1 - m.x0), (int)(m.y1 + under - m.y0), SWP_NOACTIVATE);
            InvalidateRect(s->hwnd, 0, TRUE);
        }
        Canvas c = { w, h, s->art };
        clear(&c);
        sky_draw(&c, m.x0, m.y0, S);
        for (int k = 0; k < w * h; k++) s->art[k] = s->art[k] >> 24 ? s->art[k] & 0xFFFFFF : SKY_KEY;
        enum { T = 8 };                                  // look for changes in tiles of 8 x 8 art pixels
        for (int ty = 0; ty < h; ty += T) for (int tx = 0; tx < w; tx += T) {
            bool diff = false;
            for (int y = ty; y < ty + T && y < h && !diff; y++)
                diff = memcmp(s->art + y * w + tx, s->was + y * w + tx, (size_t)(tx + T > w ? w - tx : T) * 4) != 0;
            if (diff) { RECT r = { tx * S, ty * S, (tx + T) * S, (ty + T) * S }; InvalidateRect(s->hwnd, &r, FALSE); }
        }
        memcpy(s->was, s->art, (size_t)w * h * 4);
        if (!s->shown) { SetWindowPos(s->hwnd, pet_layer.hwnd, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); s->shown = true; }
    }
    for (int i = world.mons; i < sky_n; i++) if (sky_win[i].shown) { ShowWindow(sky_win[i].hwnd, SW_HIDE); sky_win[i].shown = false; }
}

// ---- the world as he sees it ----------------------------------------------

static bool cloaked(HWND h) { int c = 0; DwmGetWindowAttribute(h, DWMWA_CLOAKED, &c, sizeof c); return c != 0; }
static bool is_sky(HWND h) { for (int i = 0; i < sky_n; i++) if (sky_win[i].hwnd == h) return true; return false; }
static bool ours(HWND h) { return is_sky(h) || h == pet_layer.hwnd || h == twin_layer.hwnd || h == snack_layer.hwnd || den_owns(h) || menu_owns(h) || h == msg_win; }
static bool frame(HWND h, RECT *r) {
    if (DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, r, sizeof *r) != S_OK && !GetWindowRect(h, r)) return false;
    return r->right - r->left > 0 && r->bottom - r->top > 0;
}
static bool usable(HWND h) {
    if (!IsWindowVisible(h) || IsIconic(h) || cloaked(h) || ours(h)) return false;
    LONG ex = GetWindowLongW(h, GWL_EXSTYLE);
    if (ex & WS_EX_TRANSPARENT) return false;          // overlays you cannot touch are not furniture
    wchar_t cls[32]; GetClassNameW(h, cls, 32);
    return wcscmp(cls, L"Progman") && wcscmp(cls, L"WorkerW") && wcscmp(cls, L"Shell_TrayWnd") && wcscmp(cls, L"Shell_SecondaryTrayWnd");
}
static bool live_window(intptr_t id, Area *out) {
    HWND h = (HWND)id; RECT r;
    if (!IsWindow(h) || !IsWindowVisible(h) || IsIconic(h) || cloaked(h) || !frame(h, &r)) return false;
    *out = (Area){ (float)r.left, (float)r.top, (float)r.right, (float)r.bottom };
    return true;
}

static RECT fronts[256]; static int nfront;
static BOOL CALLBACK on_window(HWND h, LPARAM lp) {
    (void)lp;
    if (!usable(h)) return TRUE;
    RECT r; if (!frame(h, &r)) return TRUE;
    float S = pet.S, y = (float)r.top;
    // the top edge, minus whatever sits in front of it
    float seg[16][2] = { { (float)r.left, (float)r.right } }; int n = 1;
    for (int i = 0; i < nfront && n; i++) {
        RECT f = fronts[i];
        if (f.top > y - 2 || f.bottom <= y - 2) continue;
        for (int s = 0; s < n; s++) {
            float a = seg[s][0], b = seg[s][1];
            if (f.right <= a || f.left >= b) continue;
            seg[s][0] = a; seg[s][1] = (float)f.left;
            if (f.right < b && n < 16) { seg[n][0] = (float)f.right; seg[n][1] = b; n++; }
        }
    }
    if (nfront < 256) fronts[nfront++] = r;
    Area m = monitor_at(&world, (r.left + r.right) / 2.f, y);
    if (y < m.y0 + 46 * S || y > m.y1 - 10 * S) return TRUE;   // no headroom, or under the taskbar
    for (int s = 0; s < n; s++) {
        float a = fmaxf(seg[s][0], m.x0), b = fminf(seg[s][1], m.x1);
        if (b - a >= 26 * S && world.ledges < 96) world.ledge[world.ledges++] = (Ledge){ a, b, y, (intptr_t)h, (float)r.left };
    }
    return TRUE;
}
static BOOL CALLBACK on_monitor(HMONITOR mon, HDC dc, LPRECT rc, LPARAM lp) {
    (void)dc; (void)rc; (void)lp;
    MONITORINFO mi = { sizeof mi };
    if (GetMonitorInfoW(mon, &mi) && world.mons < 8) {
        RECT w = mi.rcWork;
        mon_under[world.mons] = mi.rcMonitor.bottom > w.bottom ? (float)(mi.rcMonitor.bottom - w.bottom) : 0;
        world.mon[world.mons++] = (Area){ (float)w.left, (float)w.top, (float)w.right, (float)w.bottom };
    }
    return TRUE;
}
static void look_around(void) {
    world.mons = 0; world.ledges = 0; nfront = 0;
    EnumDisplayMonitors(0, 0, on_monitor, 0);
    for (int i = 0; i < world.mons; i++) {
        Area m = world.mon[i];
        world.ledge[world.ledges++] = (Ledge){ m.x0, m.x1, m.y1, 0, 0 };
    }
    EnumWindows(on_window, 0);                          // front to back
    SYSTEMTIME st; GetLocalTime(&st); world.hour = st.wHour;
    pet.winter = twin.winter = winter_on(st.wMonth, st.wDay) || getenv("TOMCOONERY_WINTER");   // the variable is for trying it out in July
    pet.snow = twin.snow = pet.winter && save.seasons;
    den_snow(pet.snow);
}

static int scale_at(float x, float y) {
    POINT pt = { (LONG)x, (LONG)y }; UINT dx = 96, dy = 96;
    GetDpiForMonitor(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), MDT_EFFECTIVE_DPI, &dx, &dy);
    static const float base[4] = { 2, 3, 4, 5 };
    int s = (int)lroundf(base[save.size] * dx / 96.f);
    return s < 1 ? 1 : s;
}

// ---- him ------------------------------------------------------------------

static void sfx(int id) { sound_play(id, save.volume); }
static void got(int k) { save_got(k); pet.hats_owned = save.hats; pet.furn_owned = save.furniture; }
static void got_hat(int h) { if (!(save.hats >> h & 1)) { save.hats |= 1u << h; pet.hats_owned = save.hats; save_write(); } }
static void summon(void);

static void dress(void) {
    pet.look = save.look; pet.mischief = save.mischief; pet.cotton = save.cotton; pet.hats_owned = save.hats; pet.furn_owned = save.furniture; pet.rare_seen = save.rare_seen;
    twin.look = save.look;
}

static void summon(void) {
    const Ledge *f = floor_at(&world, pet.x, pet.y);
    if (!f) return;
    pet_init(&twin, pet.S, GetTickCount() | 1);
    twin.sfx = sfx; twin.got = got; twin.got_hat = got_hat; twin.summon = summon;
    twin.visitor = true; twin.other = &pet; pet.other = &twin; twin.look = pet.look;
    twin.hidden = false; twin.on = 0; twin.at = *f; twin.y = f->y;
    twin.dir = pet.x < (f->x0 + f->x1) / 2 ? -1 : 1;    // walks in from the far side
    twin.x = twin.dir > 0 ? f->x0 - 30 * pet.S : f->x1 + 30 * pet.S;
    pet_start(&twin, A_TWIN); twin.dur = 40;
    twin_on = true;
}

static void show(Pet *p, Layer *l) {
    static u32 px[CW * CH];
    Canvas c = { CW, CH, px };
    if (p->hidden) { layer_hide(l); return; }
    pet_draw(p, &c);
    Box b = bounds(&c);
    float ax = p->dir > 0 ? OX + .5f : CW - OX - .5f;
    layer_show(l, &c, b, p->S, (int)lroundf(p->x - (ax - b.x0) * p->S), (int)lroundf(p->y - (OY - b.y0) * p->S));
    l->b = b; l->ax = ax; l->S = p->S; l->dir = p->dir;
}
// Between drawings only the window moves, so he glides at the full frame rate.
static void glide(Pet *p, Layer *l) {
    if (!l->shown || p->hidden) return;
    if (p->dir != l->dir || p->S != l->S) { show(p, l); return; }
    SetWindowPos(l->hwnd, 0, (int)lroundf(p->x - (l->ax - l->b.x0) * l->S), (int)lroundf(p->y - (OY - l->b.y0) * l->S), 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
}
static void show_snack(void) {
    if (!pet.snack) { layer_hide(&snack_layer); return; }
    static u32 px[16 * 16]; Canvas c = { 16, 16, px }; Pal pal; rig_palette(&pal, &pet.look);
    clear(&c); sprite_mid(&c, snack_art(pet.snack), 8, 15, &pal, false); outline(&c, INK);
    Box b = bounds(&c);
    layer_show(&snack_layer, &c, b, pet.S, (int)(pet.snackx - (8 - b.x0) * pet.S), (int)(pet.snacky - (16 - b.y0) * pet.S));
}

// ---- mouse ----------------------------------------------------------------

static double now(void) { static LARGE_INTEGER f; LARGE_INTEGER c; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return (double)c.QuadPart / f.QuadPart; }
static void menu(HWND owner);

static LRESULT CALLBACK pet_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    POINT pt; GetCursorPos(&pt);
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;       // never take focus from whatever you are doing
    case WM_LBUTTONDOWN:
        menu_close();
        SetCapture(h); pressed = true; grabbing = false; press_at = pt; press_ms = GetTickCount(); trail_n = 0;
        return 0;
    case WM_MOUSEMOVE:
        if (!pressed) return 0;
        if (!grabbing && (abs(pt.x - press_at.x) > 5 || abs(pt.y - press_at.y) > 5)) {
            world.cx = (float)pt.x; world.cy = (float)pt.y; pet_grab(&pet, &world); grabbing = pet.act == A_HELD;
        }
        trail[trail_n % 8].x = (float)pt.x; trail[trail_n % 8].y = (float)pt.y; trail[trail_n % 8].t = now(); trail_n++;
        return 0;
    case WM_LBUTTONUP: case WM_CAPTURECHANGED:
        if (!pressed) return 0;
        pressed = false;
        if (m == WM_LBUTTONUP) ReleaseCapture();
        if (grabbing) {
            float vx = 0, vy = 0; double t1 = now();
            int last = (trail_n - 1) % 8;
            for (int i = 1; i < 8 && i < trail_n; i++) {        // velocity over the last ~80 ms
                int k = (trail_n - 1 - i) % 8;
                if (t1 - trail[k].t > .09 || t1 - trail[k].t <= 0) continue;
                vx = (trail[last].x - trail[k].x) / (float)(t1 - trail[k].t); vy = (trail[last].y - trail[k].y) / (float)(t1 - trail[k].t);
            }
            if (trail_n && t1 - trail[last].t > .08) vx = vy = 0;
            pet_release(&pet, &world, vx, vy, true);
        } else if (m == WM_LBUTTONUP && GetTickCount() - press_ms < 600) pet_press(&pet, &world);
        grabbing = false;
        return 0;
    case WM_RBUTTONUP: menu(h); return 0;
    case WM_SETCURSOR: SetCursor(LoadCursor(0, pressed ? IDC_SIZEALL : IDC_HAND)); return TRUE;
    }
    return DefWindowProcW(h, m, wp, lp);
}

// ---- tray -----------------------------------------------------------------

static NOTIFYICONDATAW tray;
static void tray_add(void) {
    tray = (NOTIFYICONDATAW){ .cbSize = sizeof tray, .hWnd = msg_win, .uID = 1, .uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP, .uCallbackMessage = WM_TRAY };
    tray.hIcon = LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    MultiByteToWideChar(CP_UTF8, 0, save.name, -1, tray.szTip, 64);
    Shell_NotifyIconW(NIM_ADD, &tray);
}
static void menu(HWND owner) {
    (void)owner;
    POINT pt; GetCursorPos(&pt);
    bool play = !pet.hidden && !pet.at_home && pet.on != OFF && pet.act != A_HELD;
    MenuInfo mi = { pet.at_home, !pet.hidden && !pet.snack, save.volume != 0, play, pet.toy, pet.look };
    menu_open(pt.x, pt.y, &mi);
}
void app_menu(int id, int x, int y) {
    switch (id) {
    case MENU_OPEN: den_open(); break;
    case MENU_BERRY: case MENU_DONUT: case MENU_COTTON: {
        static const int kind[] = { SNACK_BERRY, SNACK_DONUT, SNACK_COTTON };
        Area a = monitor_at(&world, (float)x, (float)y);
        float sx = fminf(fmaxf((float)x, a.x0 + 20 * pet.S), a.x1 - 20 * pet.S);
        pet_snack(&pet, kind[id - MENU_BERRY], sx, (float)y); sfx(SFX_PLOP);
        break;
    }
    case MENU_YARN: pet_toy(&pet, !pet.toy); break;
    case MENU_SHELL: if (pet.toy) pet_toy(&pet, false); pet_shell(&pet, &world); break;
    case MENU_HOLES: if (pet.toy) pet_toy(&pet, false); pet_holes(&pet, &world); break;
    case MENU_HOME: if (pet.toy) pet_toy(&pet, false); if (pet.at_home) pet_come_back(&pet, &world); else pet_go_home(&pet); break;
    case MENU_SOUND: save.volume = save.volume ? 0 : 1; save_write(); if (save.volume) sfx(SFX_CLICK); break;
    case MENU_QUIT: if (pet.toy) pet_toy(&pet, false); if (pet.hidden) running = false; else { pet_quit(&pet); quit_t = 3; } break;
    }
}
void app_sound(int id) { sfx(id); }
void app_settings_changed(void) {
    dress(); save_write();
    MultiByteToWideChar(CP_UTF8, 0, save.name, -1, tray.szTip, 64); tray.uFlags = NIF_TIP; Shell_NotifyIconW(NIM_MODIFY, &tray);
}
void app_den_closed(void) { pet_come_back(&pet, &world); }
void app_den_opened(void) { if (!pet.hidden && pet.act != A_HOLE_IN) pet_go_home(&pet); }

static UINT taskbar_created;
static LRESULT CALLBACK msg_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_TRAY) {
        if (LOWORD(lp) == WM_LBUTTONUP || LOWORD(lp) == NIN_SELECT || LOWORD(lp) == WM_LBUTTONDBLCLK) den_open();
        else if (LOWORD(lp) == WM_RBUTTONUP || LOWORD(lp) == WM_CONTEXTMENU) menu(h);
        return 0;
    }
    if (m == WM_SHOW_DEN) { den_open(); return 0; }
    if (m == taskbar_created && taskbar_created) { tray_add(); return 0; }
    if (m == WM_DISPLAYCHANGE || m == WM_SETTINGCHANGE) { look_around(); return 0; }
    if (m == WM_QUERYENDSESSION) { save_write(); return TRUE; }
    return DefWindowProcW(h, m, wp, lp);
}

// Full-screen games, videos and slideshows: the foreground window covers its
// whole monitor (QUNS_BUSY alone is too eager; some apps hold it all day).
static bool someone_presenting(void) {
    QUERY_USER_NOTIFICATION_STATE s;
    if (SHQueryUserNotificationState(&s) == S_OK && (s == QUNS_RUNNING_D3D_FULL_SCREEN || s == QUNS_PRESENTATION_MODE)) return true;
    HWND h = GetForegroundWindow(); RECT r;
    if (!h || ours(h) || !GetWindowRect(h, &r)) return false;
    wchar_t cls[32]; GetClassNameW(h, cls, 32);
    if (!wcscmp(cls, L"Progman") || !wcscmp(cls, L"WorkerW")) return false;
    MONITORINFO mi = { sizeof mi };
    if (!GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi)) return false;
    RECT m = mi.rcMonitor;
    return r.left <= m.left && r.top <= m.top && r.right >= m.right && r.bottom >= m.bottom && !(GetWindowLongW(h, GWL_STYLE) & WS_CAPTION);
}


int WINAPI wWinMain(HINSTANCE hi, HINSTANCE prev, PWSTR cmd, int show_cmd) {
    (void)prev; (void)show_cmd; (void)cmd;
    inst = hi;
    HANDLE one = CreateMutexW(0, TRUE, L"Local\\Tomcoonery.one");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {        // already running: just open the burrow
        HWND other = FindWindowW(L"TomcooneryMsg", 0);
        if (other) PostMessageW(other, WM_SHOW_DEN, 0, 0);
        return 0;
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    gfx_init(); save_load();

    WNDCLASSW wc = { .lpfnWndProc = msg_proc, .hInstance = inst, .lpszClassName = L"TomcooneryMsg" };
    RegisterClassW(&wc);
    msg_win = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, L"Tomcoonery", WS_POPUP, 0, 0, 0, 0, 0, 0, inst, 0);
    taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    layer_init(&pet_layer, pet_proc); layer_init(&twin_layer, DefWindowProcW); layer_init(&snack_layer, DefWindowProcW);
    den_win_init(inst); menu_win_init(inst);
    tray_add();

    POINT c; GetCursorPos(&c);
    pet_init(&pet, scale_at((float)c.x, (float)c.y), GetTickCount() | 1);
    pet.sfx = sfx; pet.got = got; pet.got_hat = got_hat; pet.summon = summon;
    dress();
    world.window = live_window; world.cx = (float)c.x; world.cy = (float)c.y;
    look_around();
    pet_enter(&pet, &world);
    if (!save.seen_burrow) { save.seen_burrow = true; save_write(); den_open_later(3.5f); }   // first time: show him around

    HANDLE timer = CreateWaitableTimerExW(0, 0, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (!timer) timer = CreateWaitableTimerW(0, FALSE, 0);
    double last = now(), next_look = 0, next_draw = 0, next_sky = 0, next_top = 0, next_busy = 0, next_save = now() + 120;
    while (running) {
        MSG m;
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) running = false;
            TranslateMessage(&m); DispatchMessageW(&m);
        }
        double t = now(); float dt = (float)(t - last); last = t;
        if (t >= next_busy) {
            next_busy = t + 1;
            bool busy = someone_presenting();
            if (busy != paused) { paused = busy; if (busy) { layer_hide(&pet_layer); layer_hide(&twin_layer); layer_hide(&snack_layer); sky_hide(); } }
        }
        bool still = pet_still(&pet) && !twin_on && !den_is_open() && !grabbing;
        if (!paused) {
            POINT cp; GetCursorPos(&cp); world.cx = (float)cp.x; world.cy = (float)cp.y;
            if (t >= next_look) { next_look = t + (still ? .5 : .125); look_around(); }
            int S = scale_at(pet.x, pet.y - 10);
            if (S != pet.S && pet.on != OFF) pet.S = twin.S = S;
            sky_tick(&world, pet.snow, pet.S, dt);
            pet.snowing = twin.snowing = sky_snowing(); pet.snow_depth = twin.snow_depth = sky_depth();
            pet_tick(&pet, &world, dt);
            save.cotton = pet.cotton; save.rare_seen = pet.rare_seen;
            if (twin_on) { pet_tick(&twin, &world, dt); if (twin.hidden) { twin_on = false; layer_hide(&twin_layer); pet.other = 0; } }
            if (quit_t >= 0 && ((quit_t -= dt) <= 0 || (pet.hidden && pet.act == A_AWAY))) running = false;
            if (t >= next_draw) {
                next_draw = t + (still ? .1 : 1 / 15.0);        // drawings change at 15 frames a second
                show(&pet, &pet_layer);
                if (twin_on) show(&twin, &twin_layer);
                show_snack();
            } else { glide(&pet, &pet_layer); if (twin_on) glide(&twin, &twin_layer); }
            if (t >= next_sky) { next_sky = t + (pet.toy ? 1 / 30.0 : 1 / 15.0); if (sky_awake()) sky_show(pet.S); else sky_hide(); }
            if (t >= next_top && !menu_is_open()) {
                next_top = t + 2; SetWindowPos(pet_layer.hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                for (int i = 0; i < sky_n; i++) if (sky_win[i].shown) SetWindowPos(sky_win[i].hwnd, pet_layer.hwnd, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            }
        }
        den_tick(dt); menu_tick(dt);
        sound_tick();
        if (t >= next_save) { next_save = t + 300; save_write(); }

        double wait = paused ? .5 : den_is_open() || menu_is_open() ? 1 / 30.0 : still ? (sky_awake() ? 1 / 15.0 : .1) : 1 / 60.0;
        LARGE_INTEGER due = { .QuadPart = -(LONGLONG)(wait * 1e7) };
        SetWaitableTimer(timer, &due, 0, 0, 0, FALSE);
        MsgWaitForMultipleObjectsEx(1, &timer, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    }
    save_write();
    sound_stop();
    Shell_NotifyIconW(NIM_DELETE, &tray);
    ReleaseMutex(one);
    return 0;
}

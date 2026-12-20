// Tomcoonery on a Mac: looks at the desktop, hands the raccoon a picture of it,
// and shows what he draws in small windows that float above everything else.
#import "mac.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include "../pet.h"
#include "../sky.h"
#include "../sound.h"
#include "../save.h"
#include "../words.h"
#include "../den.h"
#include "../menu.h"
#include "../plat.h"

void mac_menu_init(void);

static World world;
static Pet pet, twin;
static bool twin_on, running = true, paused, grabbing, pressed;
static NSPoint press_at; static uint32_t press_ms;
static struct { float x, y; double t; } trail[8]; static int trail_n;
static float quit_t = -1;
static NSStatusItem *tray;

static double now(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec + ts.tv_nsec * 1e-9; }

// ---- floating windows ---------------------------------------------------------

@interface FloatPanel : NSPanel @end
@implementation FloatPanel
- (BOOL)canBecomeKeyWindow { return NO; }
- (BOOL)canBecomeMainWindow { return NO; }
@end
@interface PetView : PixelView @end

@interface Layer : NSObject {
@public
    FloatPanel *win; PixelView *view; BOOL shown;
    Box b; float ax; int S, dir;
    float fx, fy; int pw, ph; u32 *px;               // where it is and what it shows, for telling clicks from clicks-through
}
@end
@implementation Layer
- (void)dealloc { free(px); }
@end
static Layer *pet_layer, *twin_layer, *snack_layer;

static Layer *layer_new(BOOL clickable) {
    Layer *l = [Layer new];
    l->win = [[FloatPanel alloc] initWithContentRect:NSMakeRect(0, 0, 1, 1) styleMask:NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel
                                             backing:NSBackingStoreBuffered defer:NO];
    FloatPanel *w = l->win;
    w.releasedWhenClosed = NO; w.opaque = NO; w.backgroundColor = NSColor.clearColor; w.hasShadow = NO;
    w.level = NSFloatingWindowLevel; w.hidesOnDeactivate = NO; w.becomesKeyOnlyIfNeeded = YES;
    w.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorStationary | NSWindowCollectionBehaviorIgnoresCycle;
    w.ignoresMouseEvents = YES;
    l->view = clickable ? [[PetView alloc] initWithFrame:NSMakeRect(0, 0, 1, 1)] : [[PixelView alloc] initWithFrame:NSMakeRect(0, 0, 1, 1)];
    w.contentView = l->view;
    return l;
}
static void layer_place(Layer *l, float x, float y) {
    l->fx = x; l->fy = y;
    NSRect r = mac_to_cocoa(x, y, l->pw * l->S, l->ph * l->S);
    [l->win setFrameOrigin:r.origin];
}
static void layer_show(Layer *l, const Canvas *c, Box b, int S, int sx, int sy) {
    int w = b.x1 - b.x0, h = b.y1 - b.y0;
    if (w <= 0 || h <= 0) return;
    if (w * h > l->pw * l->ph || !l->px) { free(l->px); l->px = malloc((size_t)w * h * 4); }
    for (int y = 0; y < h; y++) memcpy(l->px + y * w, c->px + (b.y0 + y) * c->w + b.x0, (size_t)w * 4);
    l->pw = w; l->ph = h; l->S = S; l->fx = sx; l->fy = sy;
    CGImageRef img = mac_image(l->px, w, 0, 0, w, h);
    [l->win setFrame:mac_to_cocoa(sx, sy, w * S, h * S) display:NO];
    l->view.frame = NSMakeRect(0, 0, w * S, h * S);
    [l->view showImage:img];
    CGImageRelease(img);
    if (!l->shown) { [l->win orderFrontRegardless]; l->shown = YES; }
}
static void layer_hide(Layer *l) { if (l->shown) { [l->win orderOut:nil]; l->shown = NO; } }
// Clicks on his see-through parts go to whatever is underneath.
static bool layer_solid_at(Layer *l, NSPoint p) {
    if (!l->shown || !l->px || l->S <= 0) return false;
    int x = (int)floorf((p.x - l->fx) / l->S), y = (int)floorf((p.y - l->fy) / l->S);
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {         // a little slack around the edges
        int X = x + dx, Y = y + dy;
        if (X >= 0 && Y >= 0 && X < l->pw && Y < l->ph && l->px[Y * l->pw + X] >> 24) return true;
    }
    return false;
}

// ---- snow ---------------------------------------------------------------------------
// One click-through panel over each screen, just under his.

static Layer *sky_layer[8]; static int sky_n; static u32 *sky_px[8]; static int sky_size[8];
static void sky_hide(void) { for (int i = 0; i < sky_n; i++) layer_hide(sky_layer[i]); }
static void sky_show(int S) {
    for (int i = 0; i < world.mons; i++) {
        if (i >= sky_n) { sky_layer[i] = layer_new(NO); sky_n = i + 1; }
        Layer *l = sky_layer[i]; Area m = world.mon[i];
        int w = (int)ceilf((m.x1 - m.x0) / S), h = (int)ceilf((m.y1 - m.y0) / S);
        if (w * h > sky_size[i]) { free(sky_px[i]); sky_px[i] = malloc((size_t)w * h * 4); sky_size[i] = w * h; }
        Canvas c = { w, h, sky_px[i] };
        clear(&c);
        sky_draw(&c, m.x0, m.y0, S);
        CGImageRef img = mac_image(c.px, w, 0, 0, w, h);
        [l->win setFrame:mac_to_cocoa(m.x0, m.y0, w * S, h * S) display:NO];
        l->view.frame = NSMakeRect(0, 0, w * S, h * S);
        [l->view showImage:img];
        CGImageRelease(img);
        if (!l->shown) { l->shown = YES; [l->win orderWindow:NSWindowBelow relativeTo:pet_layer->win.windowNumber]; }
    }
    for (int i = world.mons; i < sky_n; i++) layer_hide(sky_layer[i]);
}

// ---- the world as he sees it ----------------------------------------------------

static NSRect fronts[256]; static int nfront;
static NSArray *listing(void) {
    CFArrayRef a = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID);
    return a ? CFBridgingRelease(a) : @[];
}
static bool furniture(NSDictionary *d, NSRect *r) {
    if ([d[(id)kCGWindowLayer] intValue] != 0) return false;                     // menus, the Dock, the menu bar, floating panels
    if ([d[(id)kCGWindowOwnerPID] intValue] == getpid()) return false;
    if ([d[(id)kCGWindowAlpha] doubleValue] < .05) return false;                 // invisible overlays are not furniture
    CGRect b; if (!CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)d[(id)kCGWindowBounds], &b)) return false;
    if (b.size.width < 40 || b.size.height < 40) return false;
    *r = NSRectFromCGRect(b);
    return true;
}

static struct { intptr_t id; bool ok; Area a; } seen[8]; static int nseen;
static bool live_window(intptr_t wid, Area *out) {
    for (int i = 0; i < nseen; i++) if (seen[i].id == wid) { *out = seen[i].a; return seen[i].ok; }
    bool ok = false; Area a = { 0 };
    CFArrayRef arr = CGWindowListCopyWindowInfo(kCGWindowListOptionIncludingWindow, (CGWindowID)wid);
    if (arr) {
        NSArray *list = CFBridgingRelease(arr);
        NSDictionary *d = list.firstObject; CGRect b;
        if (d && [d[(id)kCGWindowNumber] intValue] == (int)wid && [d[(id)kCGWindowIsOnscreen] boolValue]
            && CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)d[(id)kCGWindowBounds], &b)) {
            a = (Area){ (float)b.origin.x, (float)b.origin.y, (float)(b.origin.x + b.size.width), (float)(b.origin.y + b.size.height) };
            ok = true;
        }
    }
    if (nseen < 8) seen[nseen++] = (typeof(seen[0])){ wid, ok, a };
    *out = a;
    return ok;
}

static void on_window(NSRect r, intptr_t id) {
    float S = pet.S, y = (float)r.origin.y, left = (float)r.origin.x, right = (float)NSMaxX(r);
    // the top edge, minus whatever sits in front of it
    float seg[16][2] = { { left, right } }; int n = 1;
    for (int i = 0; i < nfront && n; i++) {
        NSRect f = fronts[i];
        if (f.origin.y > y - 2 || NSMaxY(f) <= y - 2) continue;
        for (int s = 0; s < n; s++) {
            float a = seg[s][0], b = seg[s][1];
            if (NSMaxX(f) <= a || f.origin.x >= b) continue;
            seg[s][0] = a; seg[s][1] = (float)f.origin.x;
            if (NSMaxX(f) < b && n < 16) { seg[n][0] = (float)NSMaxX(f); seg[n][1] = b; n++; }
        }
    }
    if (nfront < 256) fronts[nfront++] = r;
    Area m = monitor_at(&world, (left + right) / 2.f, y);
    if (y < m.y0 + 46 * S || y > m.y1 - 10 * S) return;   // no headroom, or down by the Dock
    for (int s = 0; s < n; s++) {
        float a = fmaxf(seg[s][0], m.x0), b = fminf(seg[s][1], m.x1);
        if (b - a >= 26 * S && world.ledges < 96) world.ledge[world.ledges++] = (Ledge){ a, b, y, id, left };
    }
}
static void look_around(void) {
    world.mons = 0; world.ledges = 0; nfront = 0;
    CGFloat H = NSScreen.screens.count ? NSScreen.screens[0].frame.size.height : 0;
    for (NSScreen *s in NSScreen.screens) {
        if (world.mons >= 8) break;
        NSRect v = s.visibleFrame;                                               // without the menu bar and the Dock
        float top = (float)(H - v.origin.y - v.size.height);
        world.mon[world.mons++] = (Area){ (float)v.origin.x, top, (float)NSMaxX(v), top + (float)v.size.height };
    }
    for (int i = 0; i < world.mons; i++) {
        Area m = world.mon[i];
        world.ledge[world.ledges++] = (Ledge){ m.x0, m.x1, m.y1, 0, 0 };
    }
    for (NSDictionary *d in listing()) {                                         // front to back
        NSRect r; if (furniture(d, &r)) on_window(r, [d[(id)kCGWindowNumber] intValue]);
    }
    time_t t = time(0); struct tm lt; localtime_r(&t, &lt); world.hour = lt.tm_hour;
    pet.winter = twin.winter = winter_on(lt.tm_mon + 1, lt.tm_mday) || getenv("TOMCOONERY_WINTER");   // the variable is for trying it out in July
    pet.snow = twin.snow = pet.winter && save.seasons;
    den_snow(pet.snow);
}

static int scale_at(void) {
    static const int base[4] = { 2, 3, 4, 5 };                                    // points, so Retina screens stay sharp on their own
    return base[save.size];
}

// A game, a video or a slideshow filling its screen: the front window covers all of it.
static bool someone_presenting(void) {
    CGFloat H = NSScreen.screens.count ? NSScreen.screens[0].frame.size.height : 0;
    for (NSDictionary *d in listing()) {
        NSRect r; if (!furniture(d, &r)) continue;
        for (NSScreen *s in NSScreen.screens) {
            NSRect f = s.frame; f.origin.y = H - f.origin.y - f.size.height;
            if (NSMinX(r) <= NSMinX(f) && NSMinY(r) <= NSMinY(f) && NSMaxX(r) >= NSMaxX(f) && NSMaxY(r) >= NSMaxY(f)) return true;
        }
        return false;                                                            // only the front window counts
    }
    return false;
}

// ---- him ---------------------------------------------------------------------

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
    pet_init(&twin, pet.S, plat_ticks() | 1);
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
    l->b = b; l->ax = ax; l->dir = p->dir;
}
// Between drawings only the window moves, so he glides at the full frame rate.
static void glide(Pet *p, Layer *l) {
    if (!l->shown || p->hidden) return;
    if (p->dir != l->dir || p->S != l->S) { show(p, l); return; }
    layer_place(l, lroundf(p->x - (l->ax - l->b.x0) * l->S), lroundf(p->y - (OY - l->b.y0) * l->S));
}
static void show_snack(void) {
    if (!pet.snack) { layer_hide(snack_layer); return; }
    static u32 px[16 * 16]; Canvas c = { 16, 16, px }; Pal pal; rig_palette(&pal, &pet.look);
    clear(&c); sprite_mid(&c, snack_art(pet.snack), 8, 15, &pal, false); outline(&c, INK);
    Box b = bounds(&c);
    layer_show(snack_layer, &c, b, pet.S, (int)(pet.snackx - (8 - b.x0) * pet.S), (int)(pet.snacky - (16 - b.y0) * pet.S));
}

// ---- mouse -----------------------------------------------------------------------

static void open_menu(void) {
    NSPoint pt = mac_cursor();
    bool play = !pet.hidden && !pet.at_home && pet.on != OFF && pet.act != A_HELD;
    MenuInfo mi = { pet.at_home, !pet.hidden && !pet.snack, save.volume != 0, play, pet.toy, pet.look };
    menu_open((int)pt.x, (int)pt.y, &mi);
}

@implementation PetView
- (void)cursorUpdate:(NSEvent *)e { (void)e; [(pressed ? NSCursor.closedHandCursor : NSCursor.pointingHandCursor) set]; }
- (void)updateTrackingAreas {
    for (NSTrackingArea *t in self.trackingAreas) [self removeTrackingArea:t];
    [self addTrackingArea:[[NSTrackingArea alloc] initWithRect:NSZeroRect options:NSTrackingCursorUpdate | NSTrackingActiveAlways | NSTrackingInVisibleRect owner:self userInfo:nil]];
    [super updateTrackingAreas];
}
- (void)mouseDown:(NSEvent *)e {
    if (e.modifierFlags & NSEventModifierFlagControl) return;                 // control-click is a right-click
    menu_close();
    pressed = true; grabbing = false; press_at = mac_cursor(); press_ms = plat_ticks(); trail_n = 0;
    [NSCursor.closedHandCursor set];
}
- (void)mouseDragged:(NSEvent *)e {
    (void)e;
    if (!pressed) return;
    NSPoint pt = mac_cursor();
    if (!grabbing && (fabs(pt.x - press_at.x) > 5 || fabs(pt.y - press_at.y) > 5)) {
        world.cx = (float)pt.x; world.cy = (float)pt.y; pet_grab(&pet, &world); grabbing = pet.act == A_HELD;
    }
    trail[trail_n % 8].x = (float)pt.x; trail[trail_n % 8].y = (float)pt.y; trail[trail_n % 8].t = now(); trail_n++;
}
- (void)mouseUp:(NSEvent *)e {
    if (e.modifierFlags & NSEventModifierFlagControl && !pressed) { open_menu(); return; }
    if (!pressed) return;
    pressed = false;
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
    } else if (plat_ticks() - press_ms < 600) pet_press(&pet, &world);
    grabbing = false;
    [NSCursor.pointingHandCursor set];
}
- (void)rightMouseDown:(NSEvent *)e { (void)e; }
- (void)rightMouseUp:(NSEvent *)e { (void)e; open_menu(); }
@end

// ---- the app around him -------------------------------------------------------------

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
    tray.button.toolTip = [NSString stringWithUTF8String:save.name];
}
void app_den_closed(void) { pet_come_back(&pet, &world); }
void app_den_opened(void) { if (!pet.hidden && pet.act != A_HOLE_IN) pet_go_home(&pet); }

@interface App : NSObject <NSApplicationDelegate> @end
@implementation App {
    double last, next_look, next_draw, next_sky, next_busy, next_save;
    id activity;
}
- (void)applicationDidFinishLaunching:(NSNotification *)n {
    (void)n;
    NSString *me = NSBundle.mainBundle.bundleIdentifier;
    if (me) for (NSRunningApplication *a in [NSRunningApplication runningApplicationsWithBundleIdentifier:me]) {
        if (a.processIdentifier != getpid()) {                                   // already here: just open his burrow
            [NSDistributedNotificationCenter.defaultCenter postNotificationName:@"dev.daniui.tomcoonery.burrow" object:nil userInfo:nil deliverImmediately:YES];
            [NSApp terminate:nil]; return;
        }
    }
    [NSDistributedNotificationCenter.defaultCenter addObserver:self selector:@selector(burrow) name:@"dev.daniui.tomcoonery.burrow" object:nil];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(screens) name:NSApplicationDidChangeScreenParametersNotification object:nil];
    activity = [NSProcessInfo.processInfo beginActivityWithOptions:NSActivityUserInitiatedAllowingIdleSystemSleep reason:@"He is walking around"];

    gfx_init(); save_load();
    pet_layer = layer_new(YES); twin_layer = layer_new(NO); snack_layer = layer_new(NO);
    den_init(); mac_menu_init();

    tray = [NSStatusBar.systemStatusBar statusItemWithLength:NSSquareStatusItemLength];
    NSImage *img = [NSImage imageNamed:@"status"]; img.template = YES;
    tray.button.image = img;
    tray.button.toolTip = [NSString stringWithUTF8String:save.name];
    tray.button.target = self; tray.button.action = @selector(trayClicked:);
    [tray.button sendActionOn:NSEventMaskLeftMouseUp | NSEventMaskRightMouseUp];

    NSPoint c = mac_cursor();
    pet_init(&pet, scale_at(), plat_ticks() | 1);
    pet.sfx = sfx; pet.got = got; pet.got_hat = got_hat; pet.summon = summon;
    dress();
    world.window = live_window; world.cx = (float)c.x; world.cy = (float)c.y;
    look_around();
    pet_enter(&pet, &world);
    if (!save.seen_burrow) { save.seen_burrow = true; save_write(); den_open_later(3.5f); }   // first time: show him around

    double t = now(); last = t; next_save = t + 120;
    [self tick];
}
- (void)burrow { den_open(); }
- (void)screens { look_around(); }
- (BOOL)applicationShouldHandleReopen:(NSApplication *)a hasVisibleWindows:(BOOL)v { (void)a; (void)v; den_open(); return NO; }
- (void)applicationWillTerminate:(NSNotification *)n { (void)n; save_write(); sound_stop(); }
- (void)trayClicked:(id)sender {
    (void)sender;
    NSEvent *e = NSApp.currentEvent;
    if (e.type == NSEventTypeRightMouseUp || (e.modifierFlags & NSEventModifierFlagControl)) open_menu();
    else den_open();
}
- (void)tick {
    double t = now(); float dt = (float)(t - last); last = t;
    if (dt > .25f) dt = .25f;                                                    // after the Mac wakes up
    nseen = 0;
    if (t >= next_busy) {
        next_busy = t + 1;
        bool busy = someone_presenting();
        if (busy != paused) { paused = busy; if (busy) { layer_hide(pet_layer); layer_hide(twin_layer); layer_hide(snack_layer); sky_hide(); } }
    }
    bool still = pet_still(&pet) && !twin_on && !den_is_open() && !grabbing;
    if (!paused) {
        NSPoint cp = mac_cursor(); world.cx = (float)cp.x; world.cy = (float)cp.y;
        if (t >= next_look) { next_look = t + (still ? .5 : .125); look_around(); }
        int S = scale_at();
        if (S != pet.S && pet.on != OFF) pet.S = twin.S = S;
        sky_tick(&world, pet.snow, pet.S, dt);
        pet.snowing = twin.snowing = sky_snowing(); pet.snow_depth = twin.snow_depth = sky_depth();
        if (getenv("TOMCOONERY_PLAY")) {                // starts the games by themselves, for trying them out
            static double t0 = -1; static int stage = 0; if (t0 < 0) t0 = t;
            if (stage == 0 && t - t0 > 8 && pet.on != OFF && !pet.hidden) { pet_shell(&pet, &world); stage = 1; }
            if (stage == 1 && t - t0 > 48 && pet.on != OFF && !pet.hidden) { pet_toy(&pet, true); stage = 2; }
            if (stage == 2 && t - t0 > 62 && pet.on != OFF && !pet.hidden) { pet_toy(&pet, false); pet_holes(&pet, &world); stage = 3; }
        }
        pet_tick(&pet, &world, dt);
        save.cotton = pet.cotton; save.rare_seen = pet.rare_seen;
        if (twin_on) { pet_tick(&twin, &world, dt); if (twin.hidden) { twin_on = false; layer_hide(twin_layer); pet.other = 0; } }
        if (quit_t >= 0 && ((quit_t -= dt) <= 0 || (pet.hidden && pet.act == A_AWAY))) running = false;
        if (t >= next_draw) {
            next_draw = t + (still ? .1 : 1 / 15.0);        // drawings change at 15 frames a second
            show(&pet, pet_layer);
            if (twin_on) show(&twin, twin_layer);
            show_snack();
        } else { glide(&pet, pet_layer); if (twin_on) glide(&twin, twin_layer); }
        if (t >= next_sky) { next_sky = t + (pet.toy ? 1 / 30.0 : 1 / 15.0); if (sky_awake()) sky_show(pet.S); else sky_hide(); }
        bool solid = pressed || layer_solid_at(pet_layer, cp);
        if (pet_layer->win.ignoresMouseEvents == solid) pet_layer->win.ignoresMouseEvents = !solid;
    }
    den_tick(dt); menu_tick(dt);
    sound_tick();
    if (t >= next_save) { next_save = t + 300; save_write(); }
    if (!running) { save_write(); sound_stop(); [NSApp terminate:nil]; return; }

    double wait = paused ? .5 : den_is_open() || menu_is_open() ? 1 / 30.0 : still ? (sky_awake() ? 1 / 15.0 : .1) : 1 / 60.0;
    NSTimer *timer = [NSTimer timerWithTimeInterval:wait target:self selector:@selector(tick) userInfo:nil repeats:NO];
    timer.tolerance = wait / 10;
    [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
}
@end

int main(int argc, const char **argv) {
    (void)argc; (void)argv;
    @autoreleasepool {
        NSApplication *app = NSApplication.sharedApplication;
        app.activationPolicy = NSApplicationActivationPolicyAccessory;          // no Dock icon: he lives in the menu bar
        static App *delegate; delegate = [App new];
        app.delegate = delegate;
        [app run];
    }
    return 0;
}

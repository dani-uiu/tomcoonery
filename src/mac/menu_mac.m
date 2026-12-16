// The right-click card's window on a Mac. menu.c draws it; this shows the
// picture and passes the mouse and keyboard back in art pixels.
#import "mac.h"
#include "../menu.h"
#include "../plat.h"

@interface CardWindow : NSPanel @end
@implementation CardWindow
- (BOOL)canBecomeKeyWindow { return YES; }
@end
@interface CardView : PixelView @end

static CardWindow *win; static CardView *view;
static int k = 2;
static NSRect place;

static int key_of(unsigned short code) {
    switch (code) {
    case 53: return KEY_ESC; case 48: return KEY_TAB; case 123: return KEY_LEFT; case 124: return KEY_RIGHT;
    case 126: return KEY_UP; case 125: return KEY_DOWN; case 36: case 76: return KEY_ENTER; case 49: return KEY_SPACE;
    }
    return KEY_OTHER;
}

@implementation CardView
- (void)updateTrackingAreas {
    for (NSTrackingArea *t in self.trackingAreas) [self removeTrackingArea:t];
    [self addTrackingArea:[[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingMouseMoved | NSTrackingMouseEnteredAndExited | NSTrackingCursorUpdate | NSTrackingActiveAlways | NSTrackingInVisibleRect owner:self userInfo:nil]];
    [super updateTrackingAreas];
}
- (NSPoint)art:(NSEvent *)e { NSPoint p = [self convertPoint:e.locationInWindow fromView:nil]; return NSMakePoint(p.x / k, p.y / k); }
- (void)cursor { [(menu_hand_cursor() ? NSCursor.pointingHandCursor : NSCursor.arrowCursor) set]; }
- (void)cursorUpdate:(NSEvent *)e { (void)e; [self cursor]; }
- (void)mouseMoved:(NSEvent *)e { NSPoint p = [self art:e]; menu_mouse_move((int)p.x, (int)p.y); [self cursor]; }
- (void)mouseExited:(NSEvent *)e { (void)e; menu_mouse_leave(); }
- (void)mouseDown:(NSEvent *)e { (void)e; }
- (void)mouseUp:(NSEvent *)e { NSPoint p = [self art:e]; menu_click((int)p.x, (int)p.y); }
- (void)rightMouseUp:(NSEvent *)e { NSPoint p = [self art:e]; menu_click((int)p.x, (int)p.y); }
- (BOOL)acceptsFirstResponder { return YES; }
- (void)keyDown:(NSEvent *)e { menu_key(key_of(e.keyCode), (e.modifierFlags & NSEventModifierFlagShift) != 0); }
@end

void mac_menu_init(void) {
    win = [[CardWindow alloc] initWithContentRect:NSMakeRect(0, 0, 10, 10) styleMask:NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel
                                           backing:NSBackingStoreBuffered defer:NO];
    win.releasedWhenClosed = NO; win.opaque = NO; win.backgroundColor = NSColor.clearColor; win.hasShadow = NO;
    win.level = NSPopUpMenuWindowLevel; win.hidesOnDeactivate = NO;
    win.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorFullScreenAuxiliary;
    view = [[CardView alloc] initWithFrame:NSMakeRect(0, 0, 10, 10)];
    win.contentView = view;
    menu_init();
}

void menu_plat_place(int x, int y, int W, int H, int TOP) {
    k = 2;
    CGFloat w = W * k, h = H * k;
    NSRect wa = mac_visible_area(NSMakePoint(x, y));
    CGFloat wx = x + 2, wy = y - TOP * k + 2;                     // the card's corner sits at the pointer
    if (wx + w > NSMaxX(wa)) wx = x - w + 2 * k;
    if (wy + h > NSMaxY(wa)) wy = y - h;
    if (wx < wa.origin.x) wx = wa.origin.x;
    if (wy < wa.origin.y) wy = wa.origin.y;
    place = mac_to_cocoa(wx, wy, w, h);
    [win setFrame:place display:NO];
    view.frame = NSMakeRect(0, 0, w, h); view.zoom = k;
}
void menu_plat_present(const u32 *px, int W, int H) {
    CGImageRef img = mac_image(px, W, 0, 0, W, H);
    [view showImage:img];
    CGImageRelease(img);
}
void menu_plat_show(void) { mac_take_focus(); [win makeKeyAndOrderFront:nil]; [win makeFirstResponder:view]; }
void menu_plat_hide(void) { [win orderOut:nil]; mac_give_back_focus(); }
bool menu_plat_visible(void) { return win.isVisible; }
bool menu_plat_focused(void) { return win.isKeyWindow && NSApp.isActive; }

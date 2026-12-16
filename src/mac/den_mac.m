// The burrow's window on a Mac. den.c draws it; this shows the picture and
// passes the mouse and keyboard back in art pixels.
#import "mac.h"
#include "../den.h"
#include "../plat.h"

@interface DenWindow : NSWindow @end
@implementation DenWindow
- (BOOL)canBecomeKeyWindow { return YES; }
- (BOOL)canBecomeMainWindow { return YES; }
@end

@interface DenView : PixelView @end

static DenWindow *win; static DenView *view;
static int k = 3;
static NSPoint drag_from, win_from; static BOOL dragging;

static int key_of(unsigned short code) {
    switch (code) {
    case 53: return KEY_ESC; case 48: return KEY_TAB; case 123: return KEY_LEFT; case 124: return KEY_RIGHT;
    case 126: return KEY_UP; case 125: return KEY_DOWN; case 36: case 76: return KEY_ENTER; case 49: return KEY_SPACE;
    }
    return KEY_OTHER;
}

@implementation DenView
- (void)updateTrackingAreas {
    for (NSTrackingArea *t in self.trackingAreas) [self removeTrackingArea:t];
    [self addTrackingArea:[[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingMouseMoved | NSTrackingMouseEnteredAndExited | NSTrackingCursorUpdate | NSTrackingActiveAlways | NSTrackingInVisibleRect owner:self userInfo:nil]];
    [super updateTrackingAreas];
}
- (NSPoint)art:(NSEvent *)e { NSPoint p = [self convertPoint:e.locationInWindow fromView:nil]; return NSMakePoint(p.x / k, p.y / k); }
- (void)cursor { [(den_hand_cursor() ? NSCursor.pointingHandCursor : NSCursor.arrowCursor) set]; }
- (void)cursorUpdate:(NSEvent *)e { (void)e; [self cursor]; }
- (void)mouseMoved:(NSEvent *)e { NSPoint p = [self art:e]; den_mouse_move(p.x, p.y); [self cursor]; }
- (void)mouseExited:(NSEvent *)e { (void)e; if (!dragging) den_mouse_leave(); }
- (void)mouseDown:(NSEvent *)e {
    NSPoint p = [self art:e];
    den_mouse_down(p.x, p.y);
    if ((dragging = den_dragging_window())) { drag_from = NSEvent.mouseLocation; win_from = win.frame.origin; }
}
- (void)mouseDragged:(NSEvent *)e {
    if (dragging) {
        NSPoint m = NSEvent.mouseLocation;
        [win setFrameOrigin:NSMakePoint(win_from.x + m.x - drag_from.x, win_from.y + m.y - drag_from.y)];
    }
    NSPoint p = [self art:e]; den_mouse_move(p.x, p.y);
}
- (void)mouseUp:(NSEvent *)e { NSPoint p = [self art:e]; dragging = NO; den_mouse_up(p.x, p.y); [self cursor]; }
- (BOOL)acceptsFirstResponder { return YES; }
- (void)keyDown:(NSEvent *)e {
    if ((e.modifierFlags & NSEventModifierFlagCommand) && [e.charactersIgnoringModifiers isEqualToString:@"w"]) { den_close(); return; }
    if (e.modifierFlags & NSEventModifierFlagCommand) { [super keyDown:e]; return; }
    den_key(key_of(e.keyCode), (e.modifierFlags & NSEventModifierFlagShift) != 0);
    if (!den_is_open()) return;
    if (e.keyCode == 51) { den_char(8); return; }
    if (e.keyCode == 36 || e.keyCode == 76) { den_char('\r'); return; }
    if (e.keyCode == 53) { den_char(27); return; }
    NSString *s = e.characters;
    for (NSUInteger i = 0; i < s.length; i++) {
        unichar c = [s characterAtIndex:i];
        if (c >= 32 && c != 127 && (c < 0xF700 || c > 0xF8FF) && !(c >= 0xD800 && c <= 0xDFFF)) den_char(c);
    }
}
@end

void den_plat_open(int W, int H, const char *title) {
    NSRect wa = mac_visible_area(mac_cursor());
    k = 1; while ((k + 1) * W <= wa.size.width * 9 / 10 && (k + 1) * H <= wa.size.height * 9 / 10) k++;
    CGFloat w = W * k, h = H * k;
    NSRect r = mac_to_cocoa(wa.origin.x + (wa.size.width - w) / 2, wa.origin.y + (wa.size.height - h) / 2, w, h);
    win = [[DenWindow alloc] initWithContentRect:r styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
    win.releasedWhenClosed = NO;
    win.opaque = NO; win.backgroundColor = NSColor.clearColor; win.hasShadow = NO;
    win.title = [NSString stringWithUTF8String:title] ?: @"Tomcoonery";
    win.collectionBehavior = NSWindowCollectionBehaviorMoveToActiveSpace;
    view = [[DenView alloc] initWithFrame:NSMakeRect(0, 0, w, h)];
    view.zoom = k;
    win.contentView = view;
    dragging = NO;
}
void den_plat_present(const u32 *px, int W, int H) {
    if (!view) return;
    CGImageRef img = mac_image(px, W, 0, 0, W, H);
    [view showImage:img];
    CGImageRelease(img);
}
void den_plat_show(void) { mac_take_focus(); [win makeKeyAndOrderFront:nil]; [win makeFirstResponder:view]; }
void den_plat_raise(void) { mac_take_focus(); [win makeKeyAndOrderFront:nil]; }
void den_plat_close(void) {
    if (!win) return;
    [win orderOut:nil]; win.contentView = nil; win = nil; view = nil;
    mac_give_back_focus();
}
void den_plat_cursor(float *x, float *y) {
    NSPoint p = [view convertPoint:win.mouseLocationOutsideOfEventStream fromView:nil];
    *x = p.x / k; *y = p.y / k;
}

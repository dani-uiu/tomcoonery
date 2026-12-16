// Small things every part of the Mac side needs.
#import "mac.h"
#include "../plat.h"
#include "../words.h"
#include "../den.h"
#include <string.h>
#include <time.h>

uint32_t plat_ticks(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}
int lang_guess(void) {
    NSString *l = NSLocale.preferredLanguages.firstObject;
    return l && [l hasPrefix:@"es"];
}

static CGFloat main_h(void) { return NSScreen.screens.count ? NSScreen.screens[0].frame.size.height : 0; }
NSPoint mac_cursor(void) { NSPoint p = NSEvent.mouseLocation; return NSMakePoint(p.x, main_h() - p.y); }
NSRect mac_to_cocoa(CGFloat x, CGFloat y, CGFloat w, CGFloat h) { return NSMakeRect(x, main_h() - y - h, w, h); }
NSRect mac_visible_area(NSPoint p) {
    NSScreen *best = NSScreen.mainScreen; CGFloat H = main_h();
    for (NSScreen *s in NSScreen.screens) {
        NSRect f = s.frame; CGFloat top = H - f.origin.y - f.size.height;
        if (p.x >= f.origin.x && p.x < f.origin.x + f.size.width && p.y >= top && p.y < top + f.size.height) { best = s; break; }
    }
    NSRect v = best.visibleFrame;
    return NSMakeRect(v.origin.x, H - v.origin.y - v.size.height, v.size.width, v.size.height);
}

CGImageRef mac_image(const u32 *px, int stride, int x0, int y0, int w, int h) {
    if (w <= 0 || h <= 0) return NULL;
    // our colours are 0xAARRGGBB with alpha 0 or 255 (or black shadow), so already premultiplied
    CFMutableDataRef data = CFDataCreateMutable(NULL, (CFIndex)w * h * 4);
    CFDataSetLength(data, (CFIndex)w * h * 4);
    u32 *dst = (u32 *)CFDataGetMutableBytePtr(data);
    for (int y = 0; y < h; y++) memcpy(dst + y * w, px + (y0 + y) * stride + x0, (size_t)w * 4);
    CGDataProviderRef prov = CGDataProviderCreateWithCFData(data);
    static CGColorSpaceRef cs; if (!cs) cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef img = CGImageCreate(w, h, 8, 32, w * 4, cs, kCGBitmapByteOrder32Little | kCGImageAlphaPremultipliedFirst,
                                   prov, NULL, false, kCGRenderingIntentDefault);
    CGDataProviderRelease(prov); CFRelease(data);
    return img;
}

static NSRunningApplication *before;
void mac_take_focus(void) {
    if (!NSApp.isActive) {
        NSRunningApplication *f = NSWorkspace.sharedWorkspace.frontmostApplication;
        if (f && f.processIdentifier != getpid()) before = f;
        [NSApp activateIgnoringOtherApps:YES];
    }
}
void mac_give_back_focus(void) {
    if (den_is_open()) return;                         // the burrow keeps it
    if (NSApp.isActive && before && !before.terminated) [before activateWithOptions:0];   // not if you already clicked into something else
    before = nil;
}

@implementation PixelView
- (instancetype)initWithFrame:(NSRect)r {
    if ((self = [super initWithFrame:r])) {
        self.wantsLayer = YES;
        self.layer.magnificationFilter = kCAFilterNearest;
        self.layer.contentsGravity = kCAGravityResize;
        self.layerContentsRedrawPolicy = NSViewLayerContentsRedrawNever;
        _zoom = 1;
    }
    return self;
}
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)e { (void)e; return YES; }
- (void)showImage:(CGImageRef)img {
    [CATransaction begin]; [CATransaction setDisableActions:YES];
    self.layer.contents = (__bridge id)img;
    [CATransaction commit];
}
@end

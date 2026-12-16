// Pieces of the Mac side that talk to each other. Coordinates are points,
// measured like on Windows: from the top-left corner of the main screen, y down.
#pragma once
// MacTypes.h has an old text-style constant called outline, which clashes with ours
#define outline mac_style_outline
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#undef outline
#include "../gfx.h"

// screen <-> Cocoa (whose y grows upwards from the bottom of the main screen)
NSPoint mac_cursor(void);
NSRect mac_to_cocoa(CGFloat x, CGFloat y, CGFloat w, CGFloat h);
NSRect mac_visible_area(NSPoint p);                 // usable part of the screen under p, top-left coordinates
// A picture of art pixels at whole-number zoom, as a CALayer's contents.
CGImageRef mac_image(const u32 *px, int stride, int x0, int y0, int w, int h);
// Gives focus back to whoever had it before a card or the burrow took it.
void mac_take_focus(void);
void mac_give_back_focus(void);
// The view used by every window of ours: shows a CGImage, pixel-sharp.
@interface PixelView : NSView
@property (nonatomic) int zoom;                     // points per art pixel
- (void)showImage:(CGImageRef)img;
@end

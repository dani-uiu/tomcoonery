// Snow, and the few things that sit on top of your windows with it: a snowman,
// a strip of ice, a snowball on its way to your cursor. Shared by both systems;
// the platform shows sky_draw() in a click-through layer over each screen.
#pragma once
#include "pet.h"

void sky_tick(const World *w, bool season, int S, float dt);   // season: winter, and you have not turned seasons off
bool sky_awake(void);                  // something to show; false means the layer can go away
bool sky_snowing(void);
float sky_depth(void);                 // how much snow sits on the window tops, in art pixels
// Paints the part of the sky whose top-left corner is the screen point (x0, y0)
// into c, one canvas pixel per art pixel. Leaves the rest of c alone.
void sky_draw(Canvas *c, float x0, float y0, int S);

// for the scenes, in screen pixels
void sky_snowman(intptr_t on, float x, float y, bool flip);   // bottom centre; stands there until the snow melts
void sky_ice(intptr_t on, float x0, float x1, float y, float secs);
void sky_throw(float x0, float y0, float x1, float y1);

// a ball of yarn hanging on a thread from the cursor, for him to swat at; screen pixels
void sky_toy(bool on, int accent);      // on: it drops from the cursor; off: it goes away
bool sky_toy_at(float *x, float *y, float *vx, float *vy);
void sky_toy_hit(float vx, float vy);   // a swat

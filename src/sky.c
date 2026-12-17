#include "sky.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define SNOW   0xFFFBF6EAu
#define SNOW2  0xFFE8EEF2u
#define EDGE   0xFFA9BCCAu
#define ICE    0xFFC4E0E0u
#define ICE2   0xFF93BCC4u
#define FLAKES 220

typedef struct { float x, y, v, w; int k; } Flake;      // screen pixels; v in art pixels a second
enum { O_SNOWMAN, O_ICE, O_BALL, O_SPLAT };
typedef struct { int kind; intptr_t on; float dx, dy, dx1, life, t; float x, y, x1, y1; bool flip; } Thing;

static const World *world;
static int S = 2;
static bool falling, season;
static float depth, until, next_snow = 8, clock;
static Flake flake[FLAKES]; static int nflake;
static Thing thing[8]; static int nthing;
static unsigned seed = 12345;
static struct { bool on; float x, y, vx, vy, spin; int accent; } toy;
enum { TOY_LEN = 30 };                                  // thread, in art pixels

static float frand(float a, float b) { seed = seed * 1103515245u + 12345u; return a + (b - a) * ((seed >> 8) & 0xFFFF) / 65535.f; }

static bool screens(float *x0, float *y0, float *x1, float *y1) {
    if (!world || !world->mons) return false;
    *x0 = *y0 = 1e9f; *x1 = *y1 = -1e9f;
    for (int i = 0; i < world->mons; i++) {
        const Area *m = &world->mon[i];
        *x0 = fminf(*x0, m->x0); *y0 = fminf(*y0, m->y0); *x1 = fmaxf(*x1, m->x1); *y1 = fmaxf(*y1, m->y1);
    }
    return true;
}
static bool on_a_screen(float x, float y) {
    for (int i = 0; i < world->mons; i++) { const Area *m = &world->mon[i]; if (x >= m->x0 && x < m->x1 && y >= m->y0 - 40 && y < m->y1) return true; }
    return false;
}
static Flake new_flake(float y) {
    float x0, y0, x1, y1; screens(&x0, &y0, &x1, &y1);
    Flake f = { frand(x0, x1), y < 0 ? y0 - frand(4, 30) * S : y, frand(7, 16), frand(0, 6.28f), (int)frand(0, 3.99f) };
    return f;
}
static int wanted(void) {                              // about one flake for every 1500 art pixels of screen
    float a = 0;
    for (int i = 0; i < world->mons; i++) a += (world->mon[i].x1 - world->mon[i].x0) * (world->mon[i].y1 - world->mon[i].y0);
    int n = (int)(a / (S * S) / 1500); return n > FLAKES ? FLAKES : n;
}

// where a thing tied to a window is now; false once the window is gone
static bool locate(Thing *o) {
    if (o->kind == O_BALL || o->kind == O_SPLAT) return true;
    if (!o->on) { o->x = o->dx; o->y = o->dy; o->x1 = o->dx1; return true; }
    Area r;
    if (!world->window || !world->window(o->on, &r)) return false;
    o->x = r.x0 + o->dx; o->y = r.y0 + o->dy; o->x1 = r.x0 + o->dx1;
    return true;
}
static void add(Thing o) {
    if (nthing == 8) { memmove(thing, thing + 1, sizeof thing[0] * 7); nthing = 7; }
    thing[nthing++] = o;
}
static Thing anchored(int kind, intptr_t on, float x, float y, float x1) {
    Thing o = { kind, on, x, y, x1, 1e9f, 0, x, y, x1, y, false };
    Area r;
    if (on && world && world->window && world->window(on, &r)) { o.dx = x - r.x0; o.dy = y - r.y0; o.dx1 = x1 - r.x0; }
    return o;
}

void sky_snowman(intptr_t on, float x, float y, bool flip) { Thing o = anchored(O_SNOWMAN, on, x, y, x); o.flip = flip; add(o); }
void sky_ice(intptr_t on, float x0, float x1, float y, float secs) { Thing o = anchored(O_ICE, on, x0, y, x1); o.life = secs; add(o); }
void sky_throw(float x0, float y0, float x1, float y1) { add((Thing){ O_BALL, 0, 0, 0, 0, .55f, 0, x0, y0, x1, y1, false }); }

bool sky_snowing(void) { return falling; }
float sky_depth(void) { return depth; }
bool sky_awake(void) { return falling || depth > 0 || nflake || nthing || toy.on; }

void sky_toy(bool on, int accent) {
    if (on && !toy.on && world) { toy.x = world->cx; toy.y = world->cy + 6 * S; toy.vx = toy.vy = 0; }
    toy.on = on; toy.accent = accent;
}
bool sky_toy_at(float *x, float *y, float *vx, float *vy) {
    if (!toy.on) return false;
    *x = toy.x; *y = toy.y; if (vx) *vx = toy.vx; if (vy) *vy = toy.vy;
    return true;
}
void sky_toy_hit(float vx, float vy) { toy.vx += vx; toy.vy += vy; }

static void toy_tick(float dt) {                        // a weight on a string that only pulls when it is taut
    if (!toy.on || !world) return;
    float ax = world->cx, ay = world->cy, L = TOY_LEN * S;
    toy.vy += 520.f * S * dt;
    toy.vx *= 1 - 1.2f * dt; toy.vy *= 1 - .6f * dt;
    float ny = toy.y + toy.vy * dt, nx = toy.x + toy.vx * dt;
    for (int i = 0; i < world->ledges; i++) {           // it can rest on a window top
        const Ledge *l = &world->ledge[i];
        if (toy.vy > 0 && toy.y <= l->y - 3 * S && ny > l->y - 3 * S && nx >= l->x0 && nx <= l->x1) {
            ny = l->y - 3 * S; toy.vy *= -.25f; toy.vx *= .8f;
        }
    }
    float dx = nx - ax, dy = ny - ay, d = sqrtf(dx * dx + dy * dy);
    if (d > L) {
        nx = ax + dx / d * L; ny = ay + dy / d * L;
        float ux = dx / d, uy = dy / d, out = toy.vx * ux + toy.vy * uy;   // take away the speed along the thread
        if (out > 0) { toy.vx -= out * ux; toy.vy -= out * uy; }
    }
    toy.vx = (nx - toy.x) / dt * .5f + toy.vx * .5f; toy.vy = (ny - toy.y) / dt * .5f + toy.vy * .5f;
    toy.spin += toy.vx * dt / (3 * S);
    toy.x = nx; toy.y = ny;
}

void sky_tick(const World *w, bool on, int scale, float dt) {
    world = w; S = scale < 1 ? 1 : scale; season = on; clock += dt;
    if (!season) { falling = false; next_snow = fminf(next_snow, 8); }
    else if (falling) { if ((until -= dt) <= 0) { falling = false; next_snow = frand(4, 12) * 60; } }
    else if ((next_snow -= dt) <= 0) { falling = true; until = frand(120, 240); }

    // snow settles while it falls and melts slowly after; faster if you turned it off
    if (falling) depth = fminf(depth + dt * .05f, 3.5f);
    else depth = fmaxf(depth - dt * (season ? 1 / 150.f : 1 / 4.f), 0);

    int want = falling ? wanted() : 0;
    while (nflake < want) flake[nflake++] = new_flake(nflake < want / 2 && clock < 2 ? -1 : -1);
    for (int i = 0; i < nflake; i++) {
        Flake *f = &flake[i];
        f->y += f->v * S * dt;
        float x0, y0, x1, y1; screens(&x0, &y0, &x1, &y1);
        if (f->y > y1) { if (i < want) *f = new_flake(-1); else { flake[i--] = flake[--nflake]; } }
    }
    if (!season && nflake) nflake = 0;

    toy_tick(dt);
    for (int i = 0; i < nthing; i++) {
        Thing *o = &thing[i];
        o->t += dt;
        bool gone = !locate(o) || o->t > o->life;
        if (o->kind == O_BALL && o->t >= o->life) { o->kind = O_SPLAT; o->t = 0; o->life = 1.6f; o->x = o->x1; o->y = o->y1; gone = false; }
        if (o->kind == O_SNOWMAN && depth <= 0) gone = true;
        if (gone) { memmove(o, o + 1, sizeof *o * (nthing - i - 1)); nthing--; i--; }
    }
}

// ---- drawing ----

static Canvas *dst; static float ox, oy;
static void dot(float sx, float sy, u32 v) {           // a screen point, as an art pixel
    int x = (int)floorf((sx - ox) / S), y = (int)floorf((sy - oy) / S);
    if (x >= 0 && y >= 0 && x < dst->w && y < dst->h) dst->px[y * dst->w + x] = v;
}
static Pal pal;
static void stamp(const char *art, float sx, float bottom, bool flip) {  // centred on sx, standing on bottom, with an ink outline
    int w, h; sprite_size(art, &w, &h);
    static u32 px[40 * 40]; Canvas t = { w + 2, h + 2, px };
    if (t.w > 40 || t.h > 40) return;
    clear(&t); sprite(&t, art, 1, 1, &pal, flip); outline(&t, INK);
    int x0 = (int)floorf((sx - ox) / S) - t.w / 2, y0 = (int)floorf((bottom - oy) / S) - t.h + 1;
    for (int y = 0; y < t.h; y++) for (int x = 0; x < t.w; x++) {
        u32 v = t.px[y * t.w + x]; int cx = x0 + x, cy = y0 + y;
        if (v && cx >= 0 && cy >= 0 && cx < dst->w && cy < dst->h) dst->px[cy * dst->w + cx] = v;
    }
}
static bool standing(const Thing *o, float x) {         // the spot is still the top of that window, not hidden behind another
    for (int i = 0; i < world->ledges; i++) {
        const Ledge *l = &world->ledge[i];
        if (l->id == o->on && fabsf(l->y - o->y) < 2 && x >= l->x0 && x <= l->x1) return true;
    }
    return false;
}

static int cap_h(const Ledge *l, int a, int a0, int a1) {
    float u = a - l->wx / S;                                  // steady while the window moves
    float h = depth + sinf(u * .45f) * .8f + sinf(u * 1.3f) * .5f;
    if (a - a0 < 3 || a1 - a < 3) h *= .5f;
    int n = (int)roundf(h);
    return n < 0 ? 0 : n;
}

void sky_draw(Canvas *c, float x0, float y0, int scale) {
    if (!world) return;
    dst = c; ox = x0; oy = y0; S = scale;
    if (!pal.c['W']) { Look l = { 0 }; rig_palette(&pal, &l); }
    // caps along every window top he could stand on, with a soft edge so they show on light windows too
    if (depth > 0) for (int i = 0; i < world->ledges; i++) {
        const Ledge *l = &world->ledge[i];
        int a0 = (int)ceilf(l->x0 / S), a1 = (int)floorf(l->x1 / S);
        int prev = 0, n = 0, next = 0;
        for (int a = a0 - 1; a <= a1; a++) {
            prev = n; n = next;
            next = a + 1 < a1 ? cap_h(l, a + 1, a0, a1) : 0;
            int top = n > prev ? n : prev; if (next > top) top = next;
            if (n > 0 && top == n) top = n + 1;              // one edge pixel above his own top
            for (int j = 0; j < n; j++) dot(a * S + .5f, l->y - (j + 1) * S + .5f, j == n - 1 ? SNOW : SNOW2);
            for (int j = n; j < top; j++) dot(a * S + .5f, l->y - (j + 1) * S + .5f, EDGE);
        }
    }
    // and on the taskbar itself: a frosted lip along its top edge with a few icicles hanging (only where the layer reaches below the floor)
    if (depth > 0) for (int i = 0; i < world->ledges; i++) {
        const Ledge *l = &world->ledge[i];
        if (l->id) continue;
        int a0 = (int)ceilf(l->x0 / S), a1 = (int)floorf(l->x1 / S), grow = (int)(depth * 1.2f);
        for (int a = a0; a < a1; a++) {
            unsigned h = (unsigned)a * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
            int lip = 1 + (depth > 1.5f && sinf(a * .37f) + sinf(a * .11f) > .3f);
            for (int j = 0; j < lip; j++) dot(a * S + .5f, l->y + j * S + .5f, j ? SNOW2 : SNOW);
            int len = h % 29 == 0 ? 4 : h % 17 == 0 ? 3 : h % 9 == 0 ? 2 : 0;
            if (len > grow) len = grow;
            for (int j = 0; j < len; j++) dot(a * S + .5f, l->y + (lip + j) * S + .5f, j == len - 1 ? ICE2 : ICE);
        }
    }
    for (int i = 0; i < nthing; i++) {
        const Thing *o = &thing[i];
        switch (o->kind) {
        case O_SNOWMAN: if (standing(o, o->x)) stamp(ART_SNOWMAN, o->x, o->y, o->flip); break;
        case O_ICE:
            for (float x = o->x; x < o->x1; x += S) if (standing(o, x)) {
                int a = (int)(x / S);
                dot(x, o->y - 2 * S + .5f, (a % 23) < 6 ? SNOW : ICE); dot(x, o->y - S + .5f, ICE2);
            }
            break;
        case O_BALL: {
            float k = o->t / o->life;
            stamp(ART_SNOWBALL, o->x + (o->x1 - o->x) * k, o->y + (o->y1 - o->y) * k - sinf(k * 3.14159f) * 12 * S + 3 * S, false);
            break;
        }
        case O_SPLAT: stamp(ART_SPLAT, o->x, o->y + 6 * S, false); break;
        }
    }
    if (toy.on) {                                       // the thread sags when it is slack
        float ax = world->cx, ay = world->cy, bx = toy.x, by = toy.y - 3 * S;
        float d = sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay)), sag = fmaxf(0, TOY_LEN * S - d) * .5f;
        int n = (int)(d / S) + 2;
        u32 tc = 0xFF000000u | accent_colour(toy.accent);
        for (int i = 1; i < n; i++) {
            float u = (float)i / n;
            dot(ax + (bx - ax) * u, ay + (by - ay) * u + sinf(u * 3.14159f) * sag, tc);
        }
        Look l = { 0, 0, 0, toy.accent }; Pal keep = pal; rig_palette(&pal, &l);
        static const char *const turn[4] = { ART_YARNBALL1, ART_YARNBALL2, ART_YARNBALL3, ART_YARNBALL4 };
        int k = ((int)floorf(toy.spin * 2) % 4 + 4) % 4;
        stamp(turn[k], toy.x, toy.y + 3 * S, false);
        pal = keep;
    }
    for (int i = 0; i < nflake; i++) {
        const Flake *f = &flake[i];
        float x = f->x + sinf(clock * 1.3f + f->w) * 3 * S;
        if (!on_a_screen(x, f->y)) continue;
        if (f->k == 0 && i % 4 == 0) {                   // a few big ones
            dot(x - S, f->y - S, SNOW); dot(x + S, f->y - S, SNOW); dot(x, f->y, SNOW); dot(x - S, f->y + S, SNOW); dot(x + S, f->y + S, SNOW);
        } else dot(x, f->y, SNOW);
    }
}

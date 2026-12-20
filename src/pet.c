#include "pet.h"
#include "sky.h"
#include <math.h>
#include <string.h>

#define GRAVITY 520.f                                   // art pixels per second squared
#define TERMINAL 520.f

float rnd(Pet *p, float a, float b) {
    p->rng ^= p->rng << 13; p->rng ^= p->rng >> 17; p->rng ^= p->rng << 5;
    return a + (b - a) * (p->rng % 65536) / 65536.f;
}
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float len(float x, float y) { return sqrtf(x * x + y * y); }

void emit(Pet *p, const char *art, float x, float y, float vx, float vy, float g, float life) {
    for (int i = 0; i < 24; i++) if (p->bit[i].life <= 0) {
        p->bit[i] = (Bit){ art, p->x / p->S + x * p->dir, p->y / p->S + y, vx * p->dir, vy, g, life };
        return;
    }
}
void bubble(Pet *p, const char *symbol, float secs) { p->bubble = symbol; p->bubble_t = secs; }

Area monitor_at(const World *w, float x, float y) {
    int best = 0; float bd = 1e30f;
    for (int i = 0; i < w->mons; i++) {
        Area m = w->mon[i];
        float dx = x < m.x0 ? m.x0 - x : x >= m.x1 ? x - m.x1 + 1 : 0;
        float dy = y < m.y0 ? m.y0 - y : y > m.y1 ? y - m.y1 : 0;
        float d = dx * 4 + dy;                          // side to side matters more than height
        if (d < bd) { bd = d; best = i; }
    }
    return w->mon[best];
}
const Ledge *floor_at(const World *w, float x, float y) {
    const Ledge *best = 0; float bd = 1e30f;
    for (int i = 0; i < w->ledges; i++) if (!w->ledge[i].id) {
        const Ledge *l = &w->ledge[i];
        float d = (x < l->x0 ? l->x0 - x : x > l->x1 ? x - l->x1 : 0) * 4 + fabsf(l->y - y);
        if (d < bd) { bd = d; best = l; }
    }
    return best;
}

void pet_init(Pet *p, int scale, u32 seed) {
    memset(p, 0, sizeof *p);
    p->S = scale; p->dir = 1; p->rng = seed ? seed : 1;
    p->on = OFF; p->loot_now = LOOT_EMPTY; p->hat_over = -1;
    p->mischief = NORMAL; p->blink_next = 2; p->skip = OFF;
    p->loot_cool = 60; p->rare_t = 2400; p->pose = pose_stand();
    p->last = A_IDLE; p->hidden = true; p->act = A_AWAY;
}
void pet_start(Pet *p, Act a) {
    if (a != A_WALK && a != A_LAND && a != A_FALL) p->last = p->act == A_WALK ? p->last : p->act;
    if (p->act == A_PIGEON && a != A_PIGEON && p->t > 1.4f) p->got_hat(HAT_PIGEON);
    if (p->act == A_DANCE && a != A_DANCE && p->t < p->dur - .3f && p->sfx) p->sfx(SFX_HUSH);   // the music stops when the dancing does
    if (a != A_PIGEON && a != A_SUIT) p->hat_over = -1;
    if (a != A_SUIT && a != A_HOLE_IN && a != A_AWAY) p->suit = false;
    if (a != A_FALL && a != A_UMBRELLA && a != A_HELD && a != A_LAND) p->snatch = false;
    p->act = a; p->t = 0; p->step = 0; p->dur = 0;
    p->inbox = false; p->hole = false; p->beam = false; p->clip = false; p->sink = 0;
}
void fall(Pet *p, float vx, float vy) {
    p->vx = vx; p->vy = vy; p->fall_from = p->y; p->on = OFF; p->thrown = false; p->spin = 0;
    pet_start(p, A_FALL);
}
void pet_enter(Pet *p, const World *w) {
    Area m = monitor_at(w, w->cx, w->cy);
    const Ledge *f = floor_at(w, (m.x0 + m.x1) / 2, m.y1);
    if (!f) return;
    p->at = *f; p->on = 0;
    p->x = f->x0 + (f->x1 - f->x0) * rnd(p, .3f, .7f); p->y = f->y;
    p->hidden = false; p->at_home = false; p->leaving = false;
    pet_start(p, A_HOLE_OUT); acts_begin(p, w);
}

// ---- mouse ----------------------------------------------------------------

void pet_press(Pet *p, const World *w) {
    if (p->act == A_SHELL) { acts_shell_click(p, w); return; }
    if (p->act == A_HOLES) { acts_holes_click(p, w); return; }
    if (p->hidden || p->act == A_HOLE_IN || p->act == A_HOLE_OUT || p->act == A_UFO) return;
    p->clicks++; p->click_t = 2.2f;
    if (p->act == A_BALLOON) { p->sfx(SFX_POP); for (int i = 0; i < 5; i++) emit(p, ART_CRUMB, 6, -50, rnd(p, -40, 40), rnd(p, -50, 10), 200, .5f); fall(p, p->vx, 0); return; }
    if (p->on == OFF) return;
    if (p->clicks >= 3 && p->mischief != CALM && p->loot_now < 0 && p->heist_cool <= 0) {
        p->clicks = 0; p->heist_cool = 90; p->tx = w->cx; pet_start(p, A_HEIST); return;
    }
    bool asleep = p->act == A_SLEEP;
    pet_start(p, A_BOOP); p->sfx(SFX_BOOP);
    bubble(p, asleep ? ART_SYM_BANG : p->clicks == 2 ? ART_SYM_WHAT : 0, .8f);
}
void pet_grab(Pet *p, const World *w) {
    if (p->hidden || p->act == A_HOLE_IN || p->act == A_UFO || p->act == A_HOLES) return;
    pet_start(p, A_HELD); p->on = OFF; p->shake = 0; p->spin = 0; p->swing = 0; p->held_t = 0; p->goalx = 0;
    p->lcx = w->cx; p->lcy = w->cy; p->bubble_t = 0; p->clicks = 0;
}
void pet_release(Pet *p, const World *w, float vx, float vy, bool moved) {
    (void)w; (void)moved;
    if (p->act != A_HELD) return;
    float S = p->S, v = len(vx, vy), cap = 700 * S;
    if (v > cap) { vx *= cap / v; vy *= cap / v; }
    bool dizzy = p->shake > 14;
    fall(p, vx, vy);
    if (v > 170 * S) { p->thrown = true; p->spin = clampf(vx / S * .035f, -14, 14) * p->dir; }
    if (dizzy) p->shake = 99;
}
void pet_toy(Pet *p, bool on) {
    sky_toy(on, p->look.accent); p->toy = on; p->toy_caught = false;
    if (on && p->on != OFF && !p->hidden && p->act != A_HELD) pet_start(p, A_TEASE);
}
void pet_shell(Pet *p, const World *w) {
    (void)w;
    if (p->hidden || p->on == OFF || p->act == A_HELD) return;
    p->shell_round = 0; pet_start(p, A_SHELL);
}
void pet_holes(Pet *p, const World *w) {
    (void)w;
    if (p->hidden || p->on == OFF || p->act == A_HELD) return;
    pet_start(p, A_HOLES);
}
void pet_snack(Pet *p, int kind, float x, float y) {
    p->snack = kind; p->snackx = x; p->snacky = y; p->snackvy = 0; p->snack_rest = false; p->snack_seen = false;
}
void pet_go_home(Pet *p) {
    p->at_home = true;
    if (p->hidden) return;
    pet_start(p, A_HOLE_IN);
}
void pet_come_back(Pet *p, const World *w) {
    if (!p->at_home && !p->hidden) return;
    p->at_home = false;
    if (p->hidden) pet_enter(p, w);
}
void pet_quit(Pet *p) { p->leaving = true; pet_go_home(p); }
bool pet_still(const Pet *p) {
    return p->hidden || ((p->act == A_SLEEP || p->act == A_SIT || p->act == A_IDLE || p->act == A_LAPTOP || p->act == A_CAMP)
        && p->on != OFF && p->ride <= 0 && !(p->snack && !p->snack_rest));
}
const char *snack_art(int k) { return k == SNACK_BERRY ? ART_BERRY : k == SNACK_DONUT ? ART_DONUT : ART_COTTON; }

// ---- body -----------------------------------------------------------------

static void stand(Pet *p, const World *w, float dt) {
    if (p->on == OFF) return;
    if (p->on == 0) {
        const Ledge *f = floor_at(w, p->x, p->y);
        if (!f) return;
        p->at = *f; p->y = f->y;                        // the taskbar may slide away or come back
        if (p->act != A_SUIT && !p->visitor) p->x = clampf(p->x, f->x0 + 8 * p->S, f->x1 - 8 * p->S);
        return;
    }
    Area r;
    if (!w->window(p->on, &r)) {                        // closed or minimised under him
        p->on = OFF; pet_start(p, A_COYOTE); p->bubble_t = 0; return;
    }
    float dx = r.x0 - p->onx, dy = r.y0 - p->ony, v = len(dx, dy) / dt;
    p->onx = r.x0; p->ony = r.y0;
    if (v > 3400.f * p->S / 3) { fall(p, clampf(dx / dt * .35f, -300 * p->S, 300 * p->S), -120 * p->S); p->thrown = true; p->spin = dx > 0 ? -6 : 6; p->skip = OFF; return; }
    if (v > 0) {
        p->x += dx; p->y = r.y0; p->tx += dx;
        if (v > 60) { if (p->ride <= 0 && (p->act == A_IDLE || p->act == A_SIT || p->act == A_WALK)) pet_start(p, A_RIDE); p->ride = .45f; }
    }
    p->y = r.y0;
    Area m = monitor_at(w, p->x, p->y);
    if (p->x < m.x0 + 6 * p->S || p->x > m.x1 - 6 * p->S) { p->skip = p->on; p->skip_t = .5f; fall(p, 0, -60 * p->S); return; }
    const Ledge *l = 0;
    for (int i = 0; i < w->ledges && !l; i++) {         // compare relative to where the window was when sampled
        const Ledge *q = &w->ledge[i]; float s = r.x0 - q->wx;
        if (q->id == p->on && p->x - s >= q->x0 - 3 * p->S && p->x - s <= q->x1 + 3 * p->S) l = q;
    }
    if (l) { p->at = *l; float s = r.x0 - l->wx; p->at.x0 += s; p->at.x1 += s; p->at.y = r.y0; p->held_t = 0; }
    else if ((p->held_t += dt) > .25f) { p->held_t = 0; p->skip = p->on; p->skip_t = .5f; fall(p, 0, -60 * p->S); }
}

static void land(Pet *p, const Ledge *l, const World *w) {
    float S = p->S, v = p->vy / S, drop = (l->y - p->fall_from) / S;
    Area r;
    p->y = l->y; p->on = l->id; p->at = *l; p->vx = p->vy = 0; p->skip = OFF; p->goalx = 0;
    if (l->id && w->window(l->id, &r)) { p->onx = r.x0; p->ony = r.y0; p->y = r.y0; }
    bool floating = p->act == A_UMBRELLA, hard = !floating && ((p->thrown && v > 300) || drop > 260 || p->shake > 50);
    if (!floating && v > 260) p->sfx(SFX_THUD);
    if (v > 150) { emit(p, ART_PUFF1, -10, 0, -26, -8, 0, .35f); emit(p, ART_PUFF1, 10, 0, 26, -8, 0, .35f); }
    bool snatch = p->snatch;
    p->shake = 0; p->snatch = false;
    if (snatch && p->toy_caught) { pet_start(p, A_YARN); return; }   // got the yarn: straight on his back with it
    if (snatch) { pet_start(p, p->loot_now == LOOT_CURSOR ? A_SHOW : A_PAWS); return; }
    pet_start(p, hard ? A_DIZZY : A_LAND);
}

void drop_through(Pet *p, const World *w, float dt) {
    float S = p->S, y0 = p->y;
    bool brolly = p->act == A_UMBRELLA;
    if (brolly) { p->vy += (42 * S - p->vy) * fminf(1, dt * 5); p->vx += (clampf(p->goalx - p->x, -46 * S, 46 * S) - p->vx) * fminf(1, dt * 3); }
    else p->vy = fminf(p->vy + GRAVITY * S * dt, TERMINAL * S);
    p->x += p->vx * dt; p->y += p->vy * dt;

    Area m = monitor_at(w, p->x, p->y - 10 * S);
    if (p->x < m.x0 + 8 * S) { p->x = m.x0 + 8 * S; p->vx = fabsf(p->vx) * .45f; p->spin *= -.6f; }
    if (p->x > m.x1 - 8 * S) { p->x = m.x1 - 8 * S; p->vx = -fabsf(p->vx) * .45f; p->spin *= -.6f; }
    if (p->vy < 0) return;
    const Ledge *hit = 0;
    for (int i = 0; i < w->ledges; i++) {
        const Ledge *l = &w->ledge[i];
        Area gone;
        if (l->id == p->skip && p->skip_t > 0 && l->id) continue;
        if (l->id && !w->window(l->id, &gone)) continue;   // the list is a moment old
        if (l->y >= y0 - 1 && l->y <= p->y && p->x >= l->x0 && p->x <= l->x1 && (!hit || l->y < hit->y)) hit = l;
    }
    if (!hit && p->y > m.y1) hit = floor_at(w, p->x, m.y1);
    if (hit) land(p, hit, w);
}

static void feel_cursor(Pet *p, const World *w, float dt) {
    float S = p->S, dx = w->cx - p->x, dy = w->cy - (p->y - 18 * S);
    float moved = len(w->cx - p->lcx, w->cy - p->lcy);
    p->lcx = w->cx; p->lcy = w->cy;
    if (p->act == A_HELD || p->act == A_HOLE_IN || p->at_home || p->leaving) return;
    bool over = fabsf(dx) < 13 * S && fabsf(dy) < 20 * S;
    bool calm = p->act == A_IDLE || p->act == A_WALK || p->act == A_SIT || p->act == A_PETTED || p->act == A_SLEEP || p->act == A_LAPTOP || p->act == A_CAMP;
    if (over && moved > 0 && moved < 60 * S && calm && p->on != OFF) { p->pet_travel += moved; p->pet_t = .9f; }
    if ((p->pet_t -= dt) <= 0) p->pet_travel = 0;
    if (p->pet_travel > 90 * S && p->act != A_PETTED && p->loot_now < 0) pet_start(p, A_PETTED);

    // stared at: suddenly very busy
    if (!over && moved < 1 && len(dx, dy) < 95 * S && (p->act == A_IDLE || p->act == A_WALK || p->act == A_SIT)) p->stare_t += dt; else if (moved > 3) p->stare_t = 0;
    if (p->stare_t > 7 && p->stare_cool <= 0 && p->on != OFF && p->loot_now < 0) {
        p->stare_t = 0; p->stare_cool = 240; pet_start(p, A_SWEEP); p->step = 10; p->sfx(SFX_WHISTLE);
    }
    // something fast and shiny went past
    if (moved / dt > 500 * S && fabsf(dx) < 170 * S && dy > -70 * S && dy < 30 * S && p->chase_cool <= 0 && p->loot_now < 0
        && (p->act == A_IDLE || p->act == A_WALK) && p->on != OFF && p->mischief != CALM) {
        p->chase_cool = p->mischief == MENACE ? 45 : 110; pet_start(p, A_CHASE); bubble(p, ART_SYM_BANG, .6f);
    }
}

static void fall_snack(Pet *p, const World *w, float dt) {
    if (!p->snack) return;
    if (p->snack_rest) {
        Area r;
        if (!p->snack_on) { const Ledge *f = floor_at(w, p->snackx, p->snacky); if (f) p->snacky = f->y; return; }
        if (w->window(p->snack_on, &r)) {
            for (int i = 0; i < w->ledges; i++) if (w->ledge[i].id == p->snack_on && fabsf(w->ledge[i].y - p->snacky) < 4 && p->snackx >= w->ledge[i].x0 && p->snackx <= w->ledge[i].x1) return;
        }
        p->snack_rest = false; p->snackvy = 0; return;
    }
    float y0 = p->snacky;
    p->snackvy = fminf(p->snackvy + 420 * p->S * dt, 420 * p->S); p->snacky += p->snackvy * dt;
    const Ledge *hit = 0;
    for (int i = 0; i < w->ledges; i++) {
        const Ledge *l = &w->ledge[i];
        if (l->y >= y0 - 1 && l->y <= p->snacky && p->snackx >= l->x0 && p->snackx <= l->x1 && (!hit || l->y < hit->y)) hit = l;
    }
    if (!hit && p->snacky > monitor_at(w, p->snackx, p->snacky).y1) hit = floor_at(w, p->snackx, p->snacky);
    if (hit) { p->snacky = hit->y; p->snack_on = hit->id; p->snack_rest = true; }
}

static void tick(Pet *p, const World *w, float dt);
void pet_tick(Pet *p, const World *w, float dt) {
    if (dt > 1) dt = 1;
    for (; dt > .05f; dt -= .05f) tick(p, w, .05f);
    tick(p, w, dt);
}
static void tick(Pet *p, const World *w, float dt) {
    if (!w->mons || dt <= 0) return;
    p->clock += dt; p->t += dt;
    for (int i = 0; i < ACTS; i++) if (p->cool[i] > 0) p->cool[i] -= dt;
    float *cool[] = { &p->bubble_t, &p->click_t, &p->stare_cool, &p->chase_cool, &p->heist_cool, &p->skip_t, &p->ride, &p->loot_cool };
    for (unsigned i = 0; i < sizeof cool / sizeof *cool; i++) if (*cool[i] > 0) *cool[i] -= dt;
    if (p->click_t <= 0) p->clicks = 0;
    if (!p->hidden) p->rare_t -= dt * (p->mischief == MENACE ? 2 : 1);
    if ((p->blink += dt) > p->blink_next + .13f) { p->blink = 0; p->blink_next = rnd(p, 1.2f, 5); }
    for (int i = 0; i < 24; i++) if (p->bit[i].life > 0) {
        Bit *b = &p->bit[i]; b->life -= dt; b->vy += b->g * dt; b->x += b->vx * dt; b->y += b->vy * dt;
    }
    fall_snack(p, w, dt);


    if (!p->hidden) { stand(p, w, dt); feel_cursor(p, w, dt); }
    
    if (p->t == 0 || p->dur == 0) acts_begin(p, w);

    float ox = p->x, oy = p->y;
    p->nback = p->nfront = p->nthread = 0; p->hold = 0;
    p->pose = pose_stand();
    acts_tick(p, w, dt);

    // tail and hat have opinions of their own
    float S = p->S, vx = (p->x - ox) / S / dt * p->dir, vy = (p->y - oy) / S / dt;
    if (p->act == A_HELD) vx = vy = 0;
    float ang = 3.05f, curl = .26f;
    switch (p->act) {
    case A_WALK: case A_CHASE: case A_HEIST: ang = p->run ? 3.3f : 3.5f + sinf(p->phase) * .12f; curl = p->run ? .1f : .16f; break;
    case A_SLEEP: ang = 2.8f; curl = -.03f; break;
    case A_SIT: case A_FISH: case A_COCOA: case A_KNIT: case A_READ: case A_GUITAR: case A_SLED: ang = 3.3f + sinf(p->clock * 1.3f) * .08f; curl = .12f + sinf(p->clock * 1.3f) * .1f; break;
    case A_HELD: ang = 1.9f; curl = -.04f; break;
    case A_PETTED: ang = 3.4f + sinf(p->clock * 7) * .2f; curl = .22f; break;
    case A_CLIMB: ang = 2.2f; curl = .12f; break;
    case A_KNOCK: case A_RUMMAGE: ang = 3.6f + sinf(p->clock * 11) * .25f; curl = .12f; break;
    case A_DANCE: ang = 3.5f + sinf(p->clock * 13.8f) * .3f; curl = .2f; break;
    case A_COYOTE: ang = 4.2f; curl = .02f; break;
    default: ang += sinf(p->clock * 1.1f) * .06f; curl += sinf(p->clock * .9f) * .05f;
    }
    V2 root = pose_tail_root(&p->pose);
    float fl = (p->on == OFF || ((p->act == A_SIT || p->act == A_FISH) && p->on)) ? 99 : 0;
    int n = (int)(dt / .012f) + 1;
    for (int i = 0; i < n; i++) tail_step(&p->tail, root, ang, curl, (V2){ clampf(-vx * 2.5f, -320, 320), clampf(-vy * 2, -400, 300) }, dt / n, fl);

    float want = p->on == OFF && p->act != A_HELD && p->act != A_CLIMB ? clampf(vy * .02f, 0, 7) : 0;
    p->hat_y += (want - p->hat_y) * fminf(1, dt * 12); p->pose.hatlift = p->hat_y;

    if ((p->pose.eyes == EYE_OPEN || p->pose.eyes == EYE_SLY) && p->blink > p->blink_next) p->pose.eyes = EYE_BLINK;
}

// ---- drawing --------------------------------------------------------------

static void draw_prop(Canvas *c, const Prop *q, const Pal *pal) {
    sprite_mid(c, q->art, OX + (int)roundf(q->x), OY + (int)roundf(q->y), pal, false);
}

static void draw_box(const Pet *p, Canvas *c, const Pal *pal) {
    int bob = p->vx != 0 ? ((int)(p->phase * 2) & 1) : 0, step = p->vx != 0 ? ((int)(p->phase) & 1) : 0;
    rect(c, OX - 8, OY - 3 - step, 5, 3, pal->c['5']); rect(c, OX + 4, OY - 4 + step, 5, 3, pal->c['5']);
    int x = OX - 15, y = OY - 22 - bob;
    sprite(c, ART_BOX, x, y, pal, false);
    int look = p->pose.lookx;
    if (p->pose.eyes != EYE_BLINK) for (int e = 0; e < 2; e++) {
        int ex = x + (e ? 18 : 3) + 1;
        rect(c, ex, y + 7, 4, 2, pal->c['W']); rect(c, ex + 1 + look, y + 7, 2, 2, pal->c['K']);
    }
}

// On a window top or the taskbar, in a pose that stays on top of it. Sitting on the edge and fishing hang over it on purpose,
// and the scenes that dig or climb take care of themselves.
static bool on_top(const Pet *p) {
    if (p->on == OFF || p->hidden || p->clip || p->hole || p->inbox) return false;
    switch (p->act) {
    case A_SIT: case A_FISH: case A_HELD: case A_COYOTE: case A_CLIMB: case A_RUMMAGE: case A_HOLES: case A_SHELL:
    case A_HOLE_IN: case A_HOLE_OUT: case A_AWAY: case A_BALLOON: case A_UMBRELLA: case A_FALL: return false;
    default: return true;
    }
}

void pet_draw(const Pet *p, Canvas *c) {
    clear(c);
    if (p->hidden) return;
    Look look = p->look;
    if (p->hat_over >= 0) look.hat = p->hat_over;
    if (p->suit) look.neck = NECK_TIE;
    Pal pal; rig_palette(&pal, &look);
    static u32 spare[CW * CH];
    Canvas body = { CW, CH, spare };
    bool rot = fabsf(p->pose.rot) > .05f;

    bool spin = on_top(p) && (p->act == A_DANCE || p->act == A_TAIL);   // he may need lifting; what stands behind him must not move with him
    if (!spin) for (int i = 0; i < p->nback; i++) draw_prop(c, &p->back[i], &pal);
    for (int i = 0; i < p->nthread; i++) {
        const Thread *t = &p->thread[i];
        line(c, OX + (int)roundf(t->x0), OY + (int)roundf(t->y0), OX + (int)roundf(t->x1), OY + (int)roundf(t->y1), t->c);
    }
    if (p->inbox) draw_box(p, c, &pal);
    else {
        int sink = (int)roundf(p->sink);
        Canvas *to = rot ? &body : c;
        if (rot) clear(&body);
        rig_draw(to, &p->pose, &p->tail, &look, OX, OY + sink);
        if (p->hold) {
            int w, h; sprite_size(p->hold, &w, &h);
            sprite(to, p->hold, OX + (int)roundf(p->holdx) - w / 2, OY + sink + (int)roundf(p->holdy) - h, &pal, false);
        }
        if (rot) {
            static u32 turned[CW * CH]; Canvas t = { CW, CH, turned };
            float quant = roundf(p->pose.rot / .2618f) * .2618f;      // 15 degree steps read as drawn frames
            float ry = p->act == A_HELD ? -27 : -13;
            rotate_into(&t, &body, OX, OY + sink + ry, p->act == A_HELD ? p->pose.rot : quant);
            blit(c, &t, 0, 0);
        }
    }
    if (p->clip) rect(c, 0, OY, CW, CH - OY, 0);
    for (int i = 0; i < p->nfront; i++) draw_prop(c, &p->front[i], &pal);
    if (p->act == A_HOLES)                              // the dirt lip in front of each hole that is open
        for (int h = 0; h < 4; h++) if (holes_hole_w(p, h) > 9) sprite_mid(c, ART_HOLE_LIP, OX + (int)roundf((p->holes_cx - p->x) / p->S + HOLES_X[h]), OY + 1, &pal, false);
    if (p->dir < 0) flip_x(c);                          // CW is even, so OX lands on OX - 1: close enough to centre

    for (int i = 0; i < 24; i++) if (p->bit[i].life > 0) {
        const Bit *b = &p->bit[i];
        sprite_mid(c, b->art, OX + (int)roundf(b->x - p->x / p->S), OY + (int)roundf(b->y - p->y / p->S), &pal, false);
    }
    if (p->bubble_t > 0 && p->bubble) {                 // it hangs over his head, wherever his head is right now
        const Pose *q = &p->pose;
        float hx = q->hip.x + q->lean + q->head.x, hy = q->hip.y - 4 + q->squash * .6f + q->head.y + (p->inbox ? 0 : p->sink);
        if (p->inbox) { hx = 0; hy = -5; }                // only the box shows, and its top is lower than his head
        if (p->act == A_HELD) { hx = 0; hy = -13; }
        int cx = OX + (int)roundf(hx); if (p->dir < 0) cx = CW - 1 - cx;
        int by = OY - 53 + (int)roundf(hy + 13) - (look.hat ? 5 : 0), bx = cx + (p->dir > 0 ? 8 : -21), w, h;
        if (by < 0) by = 0;
        sprite(c, ART_BUBBLE, bx, by, &pal, false);
        sprite_size(p->bubble, &w, &h);
        sprite(c, p->bubble, bx + 7 - (w - 1) / 2, by + 6 - h / 2, &pal, false);
    }
    float hx0 = p->act == A_HOLES ? (p->holes_cx - p->x) / p->S : 0;     // the middle of the holes, from his feet
    if (p->act == A_HOLES && p->step >= 1 && p->step <= 4)         // the score, over the holes
        for (int i = 0; i < 5; i++) sprite_mid(c, i < p->holes_stars ? ART_STAR : ART_STAR_OFF, OX + (int)roundf(hx0) + (i - 2) * 10, OY - 46, &pal, false);
    if (on_top(p)) {                                    // standing on something: nothing reaches into it
        if (spin) {                                     // spinning on his head or rolling about: up, so his head stays on top
            int low = -1;
            for (int y = CH - 1; y > OY && low < 0; y--) for (int x = 0; x < CW; x++) if (c->px[y * CW + x]) { low = y; break; }
            if (low > OY) { memmove(c->px, c->px + (low - OY) * CW, (size_t)(CH - (low - OY)) * CW * sizeof *c->px); rect(c, 0, CH - (low - OY), CW, low - OY, 0); }
            static u32 behind[CW * CH]; Canvas b = { CW, CH, behind }; clear(&b);
            for (int i = 0; i < p->nback; i++) draw_prop(&b, &p->back[i], &pal);
            for (int i = 0; i < CW * CH; i++) if (!c->px[i] && behind[i]) c->px[i] = behind[i];
        }
        rect(c, 0, OY + 1, CW, CH - OY - 1, 0);         // a scarf end or a mitten lies on the window instead of hanging into it
    }
    outline(c, INK);
    if (p->act == A_HOLES) {                            // four holes, behind whatever sticks out of them
        for (int h = 0; h < 4; h++) {
            float hw = holes_hole_w(p, h); int cx = OX + (int)roundf(hx0 + HOLES_X[h]);
            if (hw > 1) for (int x = -(int)hw; x <= (int)hw; x++) for (int y = -4; y < 1; y++) {
                float ex = x / hw, ey = (y + 1.5f) / 2.6f;
                if (ex * ex + ey * ey <= 1 && !get(c, cx + x, OY + y)) put(c, cx + x, OY + y, 0xFF1D1B26);
            }
        }
        rect(c, 0, OY + 1, CW, CH - OY - 1, 0);
    }
    if (p->hole && p->holew > 1) {                      // the hole sits behind whatever sticks out of it
        for (int x = -(int)p->holew; x <= (int)p->holew; x++) for (int y = -4; y < 1; y++) {
            float ex = x / p->holew, ey = (y + 1.5f) / 2.6f;
            if (ex * ex + ey * ey <= 1 && !get(c, OX + x, OY + y)) put(c, OX + x, OY + y, 0xFF1D1B26);
        }
        rect(c, 0, OY + 1, CW, CH - OY - 1, 0);
    }
    if (p->beam) for (int y = OY - 64; y < OY; y++) {
        int half = 6 + (y - OY + 64) / 5;
        for (int x = -half; x <= half; x++) if (((x + y + (int)(p->clock * 14)) & 3) == 0 && !get(c, OX + x, y)) put(c, OX + x, y, 0xFFF9E9A0);
    }
}

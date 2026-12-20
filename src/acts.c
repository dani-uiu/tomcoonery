// What he does all day. Every act is a little scene: acts_begin() sets it up,
// acts_tick() plays it, and anything may interrupt it at any point.
#include "pet.h"
#include "sky.h"
#include <math.h>
#include <string.h>

#define PI 3.14159265f
#define G 520.f
#define WOOD 0xFF7F5643u
#define STRING 0xFFFBF6EAu

static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static int sgn(float v) { return (v > 0) - (v < 0); }
static bool night(const World *w) { return w->hour >= 22 || w->hour < 7; }

static void front(Pet *p, const char *art, float x, float y) { if (p->nfront < 5) p->front[p->nfront++] = (Prop){ art, x, y }; }
static void back(Pet *p, const char *art, float x, float y) { if (p->nback < 4) p->back[p->nback++] = (Prop){ art, x, y }; }
static void thread(Pet *p, float x0, float y0, float x1, float y1, u32 c) { if (p->nthread < 3) p->thread[p->nthread++] = (Thread){ x0, y0, x1, y1, c }; }
static void hold(Pet *p, const char *art, float x, float y) { p->hold = art; p->holdx = x; p->holdy = y; }
static void hands(Pose *q, float x0, float y0, float x1, float y1) { q->hand[0] = (V2){ x0, y0 }; q->hand[1] = (V2){ x1, y1 }; }

// true once every `period` seconds
static bool every(const Pet *p, float period, float dt) { return (int)(p->t / period) != (int)((p->t - dt) / period); }

static int cursor_side(const Pet *p, const World *w) { return (w->cx - p->x) * p->dir > 0 ? 1 : -1; }
static void look_at(Pet *p, float x, float y) {
    float dx = (x - p->x) * p->dir / p->S, dy = (y - p->y) / p->S + 22;
    p->pose.lookx = dx > 10 ? 1 : dx < -10 ? -1 : 0;
    p->pose.looky = dy > 16 ? 1 : dy < -22 ? -1 : 0;
}
static bool cursor_near(const Pet *p, const World *w, float r) {
    float dx = w->cx - p->x, dy = w->cy - (p->y - 18 * p->S);
    return dx * dx + dy * dy < r * r * p->S * p->S;
}
static float keep_on(const Pet *p, float x, float margin) {
    float m = margin * p->S;
    return p->at.x1 - p->at.x0 < 2 * m ? (p->at.x0 + p->at.x1) / 2 : clampf(x, p->at.x0 + m, p->at.x1 - m);
}

// ---- getting from one place to another ------------------------------------

static void walk_to(Pet *p, float x, Act next, bool run) {
    bool sneak = p->sneak;
    pet_start(p, A_WALK);
    p->dur = 60; p->tx = keep_on(p, x, 9); p->next = next; p->run = run; p->sneak = sneak;
}
static void travel(Pet *p, const Ledge *l, float x) {
    p->goal = *l; p->goalx = clampf(x, l->x0 + 12 * p->S, l->x1 - 12 * p->S);
    float up = (p->y - l->y) / p->S, dx = fabsf(p->goalx - p->x) / p->S;
    pet_start(p, up > 62 || (up > 0 && dx > 130) ? A_BALLOON : A_JUMP_PREP);
}
static const Ledge *pick_ledge(Pet *p, const World *w, int want) {  // want: 1 above, -1 below, 0 any
    const Ledge *best = 0; int n = 0;
    for (int i = 0; i < w->ledges; i++) {
        const Ledge *l = &w->ledge[i];
        if (l->x1 - l->x0 < 44 * p->S || (l->id == p->at.id && fabsf(l->y - p->at.y) < 2 && fabsf(l->x0 - p->at.x0) < 2)) continue;
        float up = (p->y - l->y) / p->S;
        if ((want > 0 && up < 12) || (want < 0 && up > -12)) continue;
        if (rnd(p, 0, ++n) < 1) best = l;
    }
    return best;
}
static const Ledge *snack_ledge(const Pet *p, const World *w) {
    if (p->snack && p->snack_rest) for (int i = 0; i < w->ledges; i++) {
        const Ledge *l = &w->ledge[i];
        if (l->id == p->snack_on && fabsf(l->y - p->snacky) < 6 && p->snackx >= l->x0 && p->snackx <= l->x1) return l;
    }
    return 0;
}

// Something to climb: a window's side that reaches down to him, or the edge of the screen.
static bool find_wall(Pet *p, const World *w, float *wx, int *dir, Ledge *top) {
    int n = 0; bool found = false; float S = p->S;
    for (int i = 0; i < w->ledges; i++) {
        const Ledge *l = &w->ledge[i]; Area r;
        if (!l->id || l->id == p->on || p->y - l->y < 40 * S || !w->window(l->id, &r) || r.y1 < p->y - 26 * S) continue;
        for (int side = 0; side < 2; side++) {
            float edge = side ? r.x1 : r.x0, stand = edge + (side ? 16 : -16) * S;
            if (fabsf((side ? l->x1 : l->x0) - edge) > 4) continue;
            if (stand < p->at.x0 + 4 * S || stand > p->at.x1 - 4 * S) continue;
            if (rnd(p, 0, ++n) < 1) { *wx = edge; *dir = side ? -1 : 1; *top = *l; found = true; }
        }
    }
    if (found) return true;
    Area m = monitor_at(w, p->x, p->y - 4);
    bool right = p->x > (m.x0 + m.x1) / 2;
    float edge = right ? m.x1 : m.x0;
    if (right ? p->at.x1 < edge - 2 : p->at.x0 > edge + 2) return false;
    *wx = edge; *dir = right ? 1 : -1;
    *top = (Ledge){ edge, edge, p->y - (p->y - m.y0) * rnd(p, .35f, .8f), OFF, 0 };
    return top->y < p->y - 50 * S;
}

// ---- deciding what to do --------------------------------------------------

const char *thing_art(int k) {
    if (k >= THING_FURN) return furn_art[k - THING_FURN];
    return k >= THING_HAT ? hats[k - THING_HAT].art : loot_art[k];
}

bool winter_on(int month, int day) { return month == 12 ? day >= 20 : month <= 2 || (month == 3 && day <= 20); }

static bool winter_hat(int h) { return h >= HAT_EARMUFFS && h <= HAT_ANTLERS; }
static bool winter_loot(int k) { return k >= LOOT_MITTEN && k <= LOOT_ICICLE; }
static bool winter_furn(int f) { return f == F_PINE || f == F_LIGHTS; }

int loot_pick(Pet *p) {
    // now and then it is a hat he has not got yet
    if (rnd(p, 0, 1) < .3f) {
        int k = (int)rnd(p, 1, HATS);
        for (int i = 0; i < HATS; i++, k = k % (HATS - 1) + 1)
            if (k != HAT_PIGEON && !(p->hats_owned >> k & 1) && (p->winter || !winter_hat(k))) return THING_HAT + k;
    }
    // or something for the burrow
    if (rnd(p, 0, 1) < .15f) {
        int k = (int)rnd(p, 0, FURNS);
        for (int i = 0; i < FURNS; i++, k = (k + 1) % FURNS)
            if (furn_art[k] && !(p->furn_owned >> k & 1) && (p->winter || !winter_furn(k))) return THING_FURN + k;
    }
    int k;
    do k = (int)rnd(p, 0, LOOT); while (k >= LOOT || k == LOOT_CURSOR || k == LOOT_MOON || (!p->winter && winter_loot(k)));   // those two have their own stories
    return k;
}

// Once in a long while, something nobody explains. Never the same one twice
// until all of them have happened.
static bool rare(Pet *p) {
    static const Act all[6] = { A_TINY, A_PIGEON, A_UFO, A_REFUND, A_SUIT, A_TWIN };
    if (p->rare_t > 0) return false;
    p->rare_t = 600;
    if (rnd(p, 0, 1) > .25f) return false;
    if ((p->rare_seen & 63) == 63) p->rare_seen = 0;
    int k = (int)rnd(p, 0, 5.99f);
    while (p->rare_seen >> k & 1) k = (k + 1) % 6;
    if ((all[k] == A_TWIN || all[k] == A_SUIT) && p->on != 0) return false;
    p->rare_seen |= 1u << k; p->rare_t = 3 * 3600;
    if (all[k] == A_SUIT) { pet_start(p, A_HOLE_IN); p->suit = true; return true; }   // he needs to change first
    if (all[k] == A_TWIN) p->summon();
    pet_start(p, all[k]);
    return true;
}

void acts_choose(Pet *p, const World *w) {
    float S = p->S;
    p->run = p->sneak = false;
    if (p->on == OFF) { p->goalx = 0; fall(p, 0, 0); return; }
    if (p->visitor) { pet_start(p, A_TWIN); return; }
    if (p->at_home || p->leaving) { pet_start(p, A_HOLE_IN); return; }
    if (p->toy_caught) { pet_start(p, A_YARN); return; }
    if (p->toy) { pet_start(p, A_TEASE); return; }

    const Ledge *food = snack_ledge(p, w);
    if (food) {
        if (food->id == p->on && fabsf(food->y - p->y) < 6 && p->snackx >= p->at.x0 && p->snackx <= p->at.x1) {
            float side = (p->snackx > p->x ? 9 : -9) * S, x = p->snackx - side;
            if (x < p->at.x0 + 9 * S || x > p->at.x1 - 9 * S) x = p->snackx + side;
            walk_to(p, x, A_PICK, true);
        } else travel(p, food, p->snackx);
        if (!p->snack_seen) { p->snack_seen = true; bubble(p, ART_SYM_BANG, .9f); }
        return;
    }
    if (p->loot_now >= 0) { pet_start(p, A_HOLE_IN); return; }
    if (rare(p)) return;

    bool up = p->on != 0, nt = night(w);
    const Ledge *above = pick_ledge(p, w, 1), *below = pick_ledge(p, w, -1);
    float wx = 0; int wd = 1; Ledge top = {0};
    bool wall = find_wall(p, w, &wx, &wd, &top);
    float m = p->mischief == CALM ? .3f : p->mischief == MENACE ? 2.3f : 1;
    float wide = p->at.x1 - p->at.x0;
    struct { Act a; float k; } o[] = {
        { A_IDLE, 24 }, { A_WALK, 30 }, { A_SIT, up ? 13 : 7 }, { A_SLEEP, nt ? 15 : 4 }, { A_SCRATCH, 2 }, { A_TAIL, 1.5f }, { A_STRETCH, 4 },
        { A_SNEEZE, 1.2f }, { A_LAPTOP, nt ? 1 : 3 }, { A_CAMP, nt && p->at.x1 - p->at.x0 > 110 * S ? 3 : 0 },
        { A_FISH, up && below && below->y - p->y > 70 * S ? 6 : 0 },
        { A_BALLOON, above ? 11 : 0 }, { A_JUMP_PREP, up && below ? 5 : 0 }, { A_CLIMB, wall ? 5 : 0 },
        { A_SWEEP, 2.5f * m }, { A_KNOCK, up ? 6 * m : 0 }, { A_PEEK, up ? 7 * m : 0 }, { A_BOX, 4 * m }, { A_DANCE, 2 * m },
        { A_RUMMAGE, p->loot_cool <= 0 ? (m > 1 ? 30 : 16) : 0 },
        { A_SNOWLOOK, p->snow && p->snowing ? 6 : 0 },
        { A_SNOWMAN, p->snow && p->snow_depth >= 2 && wide > 130 * S ? 3 : 0 },
        { A_SKATE, p->snow && wide > 130 * S ? 2 : 0 },
        { A_SNOWBALL, p->snow && p->snow_depth >= 1 && cursor_near(p, w, 320) ? 3 * m : 0 },
        { A_SLED, p->snow && p->snow_depth >= 1 && wide > 170 * S ? 3 : 0 },
        { A_COCOA, p->winter ? 4 : 1 }, { A_KNIT, 2.5f }, { A_READ, 3 }, { A_PAINT, 2 }, { A_GUITAR, 2 }, { A_SCOPE, nt ? 2.5f : 0 },
    };
    int n = sizeof o / sizeof *o; float sum = 0;
    for (int i = 0; i < n; i++) {
        if (o[i].a == p->last) o[i].k *= .12f;
        if (p->cool[o[i].a] > 0) o[i].k = 0;            // tricks wear thin if repeated
        sum += o[i].k;
    }
    float r = rnd(p, 0, sum); Act a = A_IDLE;
    for (int i = 0; i < n; i++) { if (r < o[i].k) { a = o[i].a; break; } r -= o[i].k; }

    static const float rest[ACTS] = { [A_KNOCK] = 420, [A_PEEK] = 360, [A_BOX] = 480, [A_DANCE] = 600, [A_LAPTOP] = 300, [A_CAMP] = 1200,
                                      [A_FISH] = 420, [A_SWEEP] = 240, [A_SNEEZE] = 300, [A_TAIL] = 600, [A_CLIMB] = 90,
                                      [A_SNOWLOOK] = 900, [A_SNOWMAN] = 1500, [A_SKATE] = 600, [A_SNOWBALL] = 300, [A_SLED] = 400, [A_COCOA] = 600,
                                      [A_KNIT] = 900, [A_READ] = 600, [A_PAINT] = 900, [A_GUITAR] = 600, [A_SCOPE] = 900 };
    p->cool[a] = rest[a] * (p->mischief == MENACE ? .6f : 1);
    switch (a) {
    case A_WALK: {
        float d = rnd(p, 40, 190) * S * (rnd(p, 0, 1) < .5f ? -1 : 1);
        if (p->x + d < p->at.x0 || p->x + d > p->at.x1) d = -d;
        walk_to(p, p->x + d, A_IDLE, rnd(p, 0, 1) < .12f * m); p->last = A_WALK; break;
    }
    case A_BALLOON: travel(p, above, rnd(p, above->x0, above->x1)); break;
    case A_JUMP_PREP: travel(p, below, clampf(p->x + rnd(p, -160, 160) * S, below->x0, below->x1)); break;
    case A_CLIMB: p->goal = top; p->goalx = wx; walk_to(p, wx - wd * 16 * S, A_CLIMB, false); break;   // his head is 16 wide that way
    case A_SKATE: walk_to(p, clampf(p->x, p->at.x0 + 60 * S, p->at.x1 - 60 * S), A_SKATE, false); break;   // room to glide both ways
    case A_SLED: walk_to(p, p->x - p->at.x0 < p->at.x1 - p->x ? p->at.x0 + 12 * S : p->at.x1 - 12 * S, A_SLED, false); break;   // the near end first
    case A_RUMMAGE: p->sneak = true; walk_to(p, clampf(rnd(p, p->at.x0, p->at.x1), p->x - 160 * S, p->x + 160 * S), A_RUMMAGE, false); break;
    default: pet_start(p, a);
    }
}

void acts_begin(Pet *p, const World *w) {
    static const float len[ACTS][2] = {
        [A_FALL] = {99,99}, [A_LAND] = {.24f,.24f}, [A_HELD] = {9999,9999}, [A_COYOTE] = {1.25f,1.25f}, [A_DIZZY] = {2.4f,2.4f}, [A_BOOP] = {.9f,.9f},
        [A_PETTED] = {60,60}, [A_RIDE] = {60,60}, [A_IDLE] = {1.5f,5}, [A_WALK] = {60,60}, [A_JUMP_PREP] = {.28f,.28f}, [A_CLIMB] = {60,60},
        [A_BALLOON] = {60,60}, [A_UMBRELLA] = {60,60}, [A_HOLE_IN] = {1.15f,1.15f}, [A_AWAY] = {4,9}, [A_HOLE_OUT] = {2.3f,2.3f},
        [A_SIT] = {9,32}, [A_SLEEP] = {50,200}, [A_SCRATCH] = {1.4f,2.4f}, [A_STRETCH] = {1.5f,1.5f}, [A_SNEEZE] = {1.7f,1.7f},
        [A_LAPTOP] = {16,40}, [A_CAMP] = {40,110}, [A_FISH] = {9,24}, [A_SWEEP] = {5,9}, [A_KNOCK] = {3.4f,3.4f}, [A_PEEK] = {7,12}, [A_BOX] = {9,18},
        [A_DANCE] = {7.3f,7.3f}, [A_RUMMAGE] = {2.1f,3.2f}, [A_SHOW] = {1.7f,1.7f}, [A_CHASE] = {4,4}, [A_POUNCE] = {.6f,.6f}, [A_PAWS] = {2.2f,2.2f},
        [A_HEIST] = {4,4}, [A_PICK] = {.7f,.7f}, [A_WASH] = {3,3}, [A_EAT] = {2.4f,2.4f}, [A_GONE] = {4.6f,4.6f},
        [A_TAIL] = {3.6f,3.6f}, [A_BOW] = {2.2f,2.2f},
        [A_TINY] = {5.5f,5.5f}, [A_PIGEON] = {12,12}, [A_UFO] = {9,9}, [A_REFUND] = {30,30}, [A_SUIT] = {120,120}, [A_TWIN] = {40,40},
        [A_SNOWLOOK] = {6,6}, [A_SNOWMAN] = {9.5f,9.5f}, [A_SKATE] = {10,18}, [A_SNOWBALL] = {4.2f,4.2f}, [A_SLED] = {60,60}, [A_COCOA] = {15,35},
        [A_KNIT] = {20,45}, [A_READ] = {20,50}, [A_PAINT] = {12,20}, [A_GUITAR] = {10,20}, [A_SCOPE] = {15,30},
        [A_TEASE] = {90,90}, [A_YARN] = {7,9}, [A_SHELL] = {600,600}, [A_HOLES] = {600,600},
    };
    if (p->dur > 0) return;
    p->dur = rnd(p, len[p->act][0], len[p->act][1]);
    if (p->act != A_FALL && p->act != A_UMBRELLA) p->vx = p->vy = 0;
    switch (p->act) {
    case A_SWEEP: if (p->step == 10) p->dur = 4.5f; break;
    case A_DANCE: p->sfx(SFX_TUNE); break;
    case A_SHOW: p->sfx(SFX_TADA); if (p->loot_now >= 0) p->got(p->loot_now); break;
    case A_HOLE_IN: case A_HOLE_OUT: p->hole = true; p->holew = 0; if (p->leaving || p->at_home) p->sfx(SFX_HOLE); break;
    case A_BALLOON: case A_JUMP_PREP: p->dir = p->goalx < p->x ? -1 : 1; break;
    case A_DIZZY: p->sfx(SFX_DIZZY); break;
    case A_UFO: p->sfx(SFX_UFO); break;
    case A_PAWS: bubble(p, ART_SYM_DOTS, 2); break;
    case A_AWAY: p->hidden = true; break;
    case A_SNOWMAN: {                                   // he builds it on the side with more room
        float S = p->S;
        p->dir = p->at.x1 - p->x > p->x - p->at.x0 ? 1 : -1;
        if ((p->dir > 0 ? p->at.x1 - p->x : p->x - p->at.x0) < 70 * S) p->dur = .1f;
        break;
    }
    case A_SLED: p->dir = p->x - p->at.x0 < p->at.x1 - p->x ? 1 : -1; p->sfx(SFX_SWISH); break;
    case A_SNOWBALL: p->dir = w->cx < p->x ? -1 : 1; break;
    case A_YARN: p->side = rnd(p, 0, 1) < .3f; p->sfx(SFX_POP); break;
    case A_SHELL:
        p->dir = 1; p->shell_cx = keep_on(p, p->x, 62); p->shell_in = 1; p->shell_pick = -1; p->side = 0; p->aux = 0;
        for (int i = 0; i < 3; i++) p->shell_slot[i] = i;
        break;
    case A_HOLES:
        p->dir = 1; p->holes_cx = keep_on(p, p->x, 70); p->holes_w = 0; p->holes_at = 1; p->holes_stars = 0; p->holes_pops = 0;
        p->holes_hit = 0; p->holes_sock = p->holes_was_sock = false; p->side = 0; p->aux = 0;
        break;
    case A_SCOPE: case A_PAINT: if ((p->dir > 0 ? p->at.x1 - p->x : p->x - p->at.x0) < 40 * p->S) p->dir = -p->dir; break;
    default: break;
    }
}

// ---- poses several scenes share -------------------------------------------

static void hop(Pose *q, float k) {                     // k 0..1 through the air
    float h = sinf(k * PI) * 5;
    q->hip.y -= h; q->foot[0].y -= h; q->foot[1].y -= h; q->hand[0].y -= h + 2; q->hand[1].y -= h + 2;
}
static void sit_down(Pet *p, bool edge, float kick) {
    Pose *q = &p->pose; float s = sinf(p->clock * 2.6f) * kick;
    q->hip = (V2){ 0, edge ? -5 : -6 }; q->squash = .6f;
    if (edge) { q->foot[0] = (V2){ 2, 6 + s }; q->foot[1] = (V2){ 7, 6 - s }; }
    else { q->foot[0] = (V2){ 4, 0 }; q->foot[1] = (V2){ 8, 0 }; }
    hands(q, 6, -4, -6, -2);
}
static void crouch(Pose *q) { q->hip.y = -6; q->squash = 1.4f; q->hands_front = true; q->looky = 1; q->lookx = 1; }
static void carry(Pet *p, const char *art) {            // held high, with enormous pride
    Pose *q = &p->pose; float b = q->hip.y + 9;
    bool hat = p->look.hat && p->hat_over < 0;
    hands(q, 7, -34 + b, -5, -34 + b);
    hold(p, art, 1 + q->head.x, -33 + b - (hat ? 5 : 0));
}
static void carry_loot(Pet *p) { if (p->loot_now >= 0) carry(p, thing_art(p->loot_now)); }

static void stride(Pet *p, float dt, float speed, float cadence) {
    Pose *q = &p->pose;
    p->phase += dt * cadence;
    float s = sinf(p->phase), c = cosf(p->phase);
    float st = p->run ? 6 : p->sneak ? 4.5f : 3.6f, li = p->run || p->sneak ? 4 : 2.2f;
    q->foot[0] = (V2){ -1 - st * s, -li * fmaxf(0, -c) }; q->foot[1] = (V2){ 1 + st * s, -li * fmaxf(0, c) };
    q->hip.y = (p->sneak ? -8 : -9) - fabsf(c) * 1.2f; q->lean = p->run ? 3 : p->sneak ? 2 : .6f;
    q->head.y = fabsf(s) > .7f ? 1 : 0; q->head.x = p->run ? 1 : 0;
    if (p->sneak) { hands(q, 11, -13 + s, 7, -12 - s); q->hands_front = true; q->eyes = EYE_SLY; q->lookx = sinf(p->clock * 2.2f) > 0 ? 1 : -1; }
    else { hands(q, 5 + 3 * s, -7, -4 - 3 * s, -7); q->lookx = 1; }
    if (p->run) { q->ears = EAR_FLAT; q->hand[0].x += 3; q->hand[0].y -= 3; }
    p->x += p->dir * speed * p->S * dt;
}
static void walk(Pet *p, float dt) { stride(p, dt, p->sneak ? 20 : 30, p->sneak ? 7 : 10); }
static void run(Pet *p, float dt) { p->run = true; stride(p, dt, 92, 19); p->run = false; }

static void pop(Pet *p) {
    p->sfx(SFX_POP);
    for (int i = 0; i < 5; i++) emit(p, ART_CRUMB, 6, -50, rnd(p, -40, 40), rnd(p, -50, 10), 200, .5f);
    p->goalx = 0; fall(p, 0, 0);
}

// The easel with the picture painted as far as k (0..1): the canvas fills in from the top.
static const char *easel(float k) {
    static char stage[4][600];
    int n = k < .25f ? 0 : k < .5f ? 1 : k < .75f ? 2 : 3;
    if (!stage[0][0]) for (int s = 0; s < 4; s++) {
        size_t len = strlen(ART_EASEL); if (len > sizeof stage[s] - 1) len = sizeof stage[s] - 1;
        memcpy(stage[s], ART_EASEL, len);
        int row = 0, col = 0, painted = 3 + s * 9 / 4;      // rows 3..11 are the picture
        for (char *c = stage[s]; *c; c++) {
            if (*c == '\n') { row++; col = 0; continue; }
            if (row >= painted && row <= 11 && col >= 3 && col <= 17 && *c != '.') *c = 'W';
            col++;
        }
    }
    return k >= 1 ? ART_EASEL : stage[n];
}

// ---- the scenes -----------------------------------------------------------

// Inside the switch, `return` means "this scene is still going, don't check the
// clock"; `break` means "carry on to the end, where a finished scene picks the
// next one".
void acts_tick(Pet *p, const World *w, float dt) {
    Pose *q = &p->pose;
    float S = p->S, t = p->t, d = p->dur, k = d > 0 ? t / d : 0, c = p->clock;
    float breath = sinf(c * 2.4f);
    q->squash = breath * .25f; q->head.y = breath > .5f ? 1 : 0;

    switch (p->act) {

    // ---- reflexes ----
    case A_FALL: case A_UMBRELLA: {
        float v = p->vy / S;
        q->eyes = v > 60 ? EYE_WIDE : EYE_OPEN; q->mouth = v > 120 ? MOUTH_O : MOUTH_NONE; q->looky = v > 0 ? 1 : -1;
        q->hip.y = -10; q->squash = -clampf(v / 300, 0, .8f);
        q->foot[0] = (V2){ -4, 1 }; q->foot[1] = (V2){ 4, 0 };
        if (p->act == A_UMBRELLA) {
            float sw = sinf(c * 2.2f) * 2;
            q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE; q->hand[0] = (V2){ 11, -24 }; q->foot[0].x += sw; q->foot[1].x += sw;
            thread(p, 11, -22, 11, -46, WOOD); back(p, ART_UMBRELLA, 11, -44);
        } else {
            float f = sinf(c * 26) * 3;
            hands(q, 9, -19 + f, -9, -19 - f);
            if (p->snatch) { hands(q, 10, -26, 4, -27); q->hands_front = true; q->eyes = EYE_WIDE; q->lookx = 1; q->looky = -1; }
            q->rot = p->spin * t;
            if (p->goalx && !p->thrown && !p->snatch && (p->goal.y - p->fall_from) / S > 130 && v > 90) { pet_start(p, A_UMBRELLA); p->dur = 60; }
        }
        if (p->snatch && p->loot_now == LOOT_EMPTY && !p->toy && cursor_near(p, w, 30)) {
            p->loot_now = LOOT_CURSOR; p->sfx(SFX_SWISH);
            for (int i = 0; i < 3; i++) emit(p, ART_STAR, rnd(p, -4, 14), rnd(p, -44, -30), rnd(p, -30, 30), rnd(p, -40, 0), 90, .5f);
        }
        if (p->snatch && p->toy && !p->toy_caught) {   // jumped for the yarn
            float bx, by;
            if (sky_toy_at(&bx, &by, 0, 0) && fabsf(bx - p->x - p->dir * 6 * S) < 14 * S && fabsf(by - p->y + 26 * S) < 16 * S) {
                sky_toy(false, p->look.accent); p->toy_caught = true; p->sfx(SFX_POP);
                for (int i = 0; i < 3; i++) emit(p, ART_STAR, rnd(p, -4, 14), rnd(p, -44, -30), rnd(p, -30, 30), rnd(p, -40, 0), 90, .5f);
            }
        }
        if (p->toy_caught) hold(p, ART_YARN, 9, -24);
        carry_loot(p);
        drop_through(p, w, dt);
        return;
    }
    case A_LAND:
        if (p->toy_caught) hold(p, ART_YARN, 9, -10);
        q->squash = 2.4f * (1 - k); q->hip.y = -9 + 3 * (1 - k); q->eyes = EYE_BLINK; q->ears = EAR_FLAT; hands(q, 9, -5, -9, -5);
        carry_loot(p); p->goalx = 0;
        break;
    case A_HELD: {                                      // swings from the scruff of his neck
        p->held_t += dt;
        float tx = w->cx, vx = (tx - p->x) / S / dt;
        float want = clampf(-vx * p->dir * .0022f, -1.1f, 1.1f);
        p->spin += ((want - p->swing) * 130 - p->spin * 7) * dt; p->swing += p->spin * dt;
        if (sgn(vx) != sgn(p->vx) && fabsf(vx) > 120) p->shake++;
        p->vx = vx; p->shake = fmaxf(0, p->shake - dt * 2.5f);
        p->x = tx; p->y = w->cy + 27 * S; q->rot = p->swing;
        float f = sinf(c * 9) * (p->held_t < 2.5f ? 2.5f : .4f);
        q->hip.y = -8; q->squash = -1; q->head.y = 0;
        q->foot[0] = (V2){ -3 - f * .5f, 3 }; q->foot[1] = (V2){ 3 + f * .5f, 3 };
        hands(q, 8, -6 + f, -8, -6 - f);
        if (p->shake > 8) { q->eyes = EYE_DIZZY; q->mouth = MOUTH_O; }
        else if (p->held_t < 2.5f) { q->eyes = EYE_WIDE; q->mouth = MOUTH_O; }
        else if (p->held_t < 10) { q->eyes = EYE_SLY; q->mouth = MOUTH_FLAT; q->ears = EAR_FLAT; hands(q, 2, -9, 3, -8); q->hands_front = true; }   // fine. whatever
        else { q->eyes = EYE_SLEEP; q->ears = EAR_FLAT; hands(q, 4, -3, -4, -3); if (every(p, 1.9f, dt)) emit(p, ART_Z, 12, -22, 5, -9, 0, 1.8f); }
        if (p->loot_now >= 0) hold(p, thing_art(p->loot_now), 8, -4);
        return;
    }
    case A_COYOTE:                                      // nobody has told gravity yet
        q->foot[0].x = -4; q->foot[1].x = 4; q->head.y = 0; q->eyes = EYE_WIDE;
        if (t > .4f && t < .8f) { q->looky = 1; q->head.y = 1; }
        if (t >= .8f) { q->mouth = MOUTH_FLAT; q->ears = EAR_FLAT; q->hand[0] = (V2){ 9, -15 }; if (!p->step) { p->step = 1; bubble(p, ART_SYM_BANG, .5f); } }
        carry_loot(p);
        if (t >= d) { p->sfx(SFX_WHISTLE_DOWN); p->goalx = 0; fall(p, 0, 0); }
        return;
    case A_DIZZY:
        q->hip.y = -7; q->squash = 1;
        if (t < .5f) { q->squash = 3; q->hip.y = -5; q->foot[0].x = -7; q->foot[1].x = 7; hands(q, 11, -3, -11, -3); q->eyes = EYE_SQUINT; q->head.y = 3; }
        else { q->eyes = EYE_DIZZY; q->head.x = sinf(t * 7) * 2.5f; q->ears = EAR_FLAT; q->mouth = MOUTH_O; }
        for (int i = 0; i < 3; i++) { float a = t * 5 + i * 2.1f; front(p, ART_STAR, cosf(a) * 13 + 1, -36 + sinf(a) * 3); }
        break;
    case A_BOOP:
        if (!p->step) { p->step = 1; emit(p, ART_STAR, rnd(p, -4, 8), -34, rnd(p, -20, 20), -30, 60, .45f); }
        look_at(p, w->cx, w->cy); q->head.x = t < .3f ? -2 : 0; hop(q, clampf(t / .35f, 0, 1));
        if (t < .45f) { q->eyes = EYE_SQUINT; q->mouth = MOUTH_O; }
        break;
    case A_PETTED:
        q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE; q->ears = EAR_FLAT; q->hip.y = -8; q->squash = .8f + sinf(c * 16) * .25f;
        q->head = (V2){ clampf((w->cx - p->x) * p->dir / S * .3f, -3, 3), 1 };
        if (every(p, 1.25f, dt) || !p->step) { p->step = 1; p->sfx(SFX_PURR); }
        if (every(p, .55f, dt)) emit(p, ART_HEART, rnd(p, -12, 12), -36, rnd(p, -6, 6), -18, 0, 1);
        if (p->pet_t > 0) return;
        p->pet_travel = 0; t = d;
        break;
    case A_RIDE: {                                      // surf's up
        float s = sinf(c * 12) * 2;
        q->hip.y = -7; q->foot[0].x = -6; q->foot[1].x = 6; hands(q, 11, -14 + s, -11, -14 - s); q->eyes = EYE_WIDE; q->head.y = 0; q->lookx = 1;
        if (p->ride > 0) return;
        t = d;
        break;
    }

    // ---- getting about ----
    case A_IDLE:
        if (cursor_near(p, w, 150)) { look_at(p, w->cx, w->cy); if (fabsf(w->cx - p->x) > 26 * S) p->dir = w->cx > p->x ? 1 : -1; }
        else { int g = (int)(t * .9f) % 4; q->lookx = g == 0 ? 1 : g == 2 ? -1 : 0; q->looky = g == 3 ? -1 : 0; }
        break;
    case A_WALK: {
        p->dir = p->tx < p->x ? -1 : 1;
        float before = p->x;
        stride(p, dt, p->run ? 92 : p->sneak ? 20 : 30, p->run ? 19 : p->sneak ? 7 : 10);
        carry_loot(p);
        if (t < d && (p->tx - before) * (p->tx - p->x) > 0) return;
        if (t < d) p->x = p->tx;
        pet_start(p, p->next);
        return;
    }
    case A_JUMP_PREP:
        crouch(q); q->hands_front = false; q->head.y = 2; hands(q, -2, -5, -9, -8); q->looky = p->goal.y > p->y ? 1 : -1;
        if (t >= d) {
            float g = G * S, up = p->y - p->goal.y, peak = fmaxf(up, 0) + 16 * S, vy = sqrtf(2 * g * peak);
            float air = vy / g + sqrtf(2 * (peak - up) / g), vx = (p->goalx - p->x) / air;
            intptr_t from = p->on;
            p->sfx(SFX_SWISH);
            fall(p, clampf(vx, -230 * S, 230 * S), -vy); p->skip = from; p->skip_t = up < 0 ? 1.2f : .2f;
        }
        return;
    case A_CLIMB: {
        bool window = p->goal.id != OFF; Area r;
        if (window && (!w->window(p->goal.id, &r) || fabsf(r.y0 - p->goal.y) > 3 || (fabsf(r.x0 - p->goalx) > 3 && fabsf(r.x1 - p->goalx) > 3))) {
            p->goalx = 0; fall(p, 0, 0); bubble(p, ART_SYM_BANG, .7f); return;             // the wall left
        }
        if (p->step == 0) { p->step = 1; p->dir = p->goalx > p->x ? 1 : -1; p->on = OFF; }
        float s = sinf(p->phase);
        q->hip.x = 1; q->lean = 1; q->head = (V2){ 1, 1 }; q->hands_front = true; q->looky = -1; q->lookx = 1;
        hands(q, 13, -21 - s * 4, 13, -21 + s * 4); q->foot[0] = (V2){ 5, -3 + s * 3 }; q->foot[1] = (V2){ 5, -3 - s * 3 };
        if (p->step == 1) {
            p->phase += dt * 8; p->y -= 24 * S * dt * (s > -.3f ? 1.2f : .5f);
            if (p->y - (window ? 14 * S : 0) <= p->goal.y) { p->step = 2; p->t = 0; }
        } else if (window) {                            // heave
            float u = clampf(t / .45f, 0, 1);
            p->y = p->goal.y + 14 * S * (1 - u); p->x = p->goalx + p->dir * S * (-16 + 26 * u);
            if (u >= 1) { p->on = p->goal.id; p->onx = r.x0; p->ony = r.y0; p->at = p->goal; pet_start(p, A_LAND); }
        } else {
            q->lookx = t > .5f ? -1 : 1; q->looky = 0;
            if (t > 1.5f) {
                const Ledge *f = floor_at(w, p->x, p->y); p->dir = -p->dir;
                if (f) { p->goal = *f; p->goalx = p->x + p->dir * rnd(p, 60, 200) * S; }
                fall(p, rnd(p, 60, 150) * S * p->dir, -150 * S);
            }
        }
        return;
    }
    case A_BALLOON: {
        float g = t / 1.1f;
        q->head.y = 0;
        if (g < 1) {                                    // huff, puff
            q->eyes = EYE_SQUINT; q->mouth = MOUTH_WHISTLE; q->squash = sinf(t * 17) * .8f; hands(q, 12, -15, 9, -14); q->hands_front = true;
            if (!p->step) { p->step = 1; p->sfx(SFX_INFLATE); }
            front(p, g < .35f ? ART_CRUMB : g < .75f ? ART_BALLOON_S : ART_BALLOON, 18, -15);
            return;
        }
        q->hand[0] = (V2){ 6, -30 }; thread(p, 6, -30, 6, -43, STRING); back(p, ART_BALLOON, 6, -42);
        if (p->step < 2) { p->step = 2; p->on = OFF; }
        bool there = p->y < p->goal.y - 8 * S;
        float steer = clampf(p->goalx - p->x, -34 * S, 34 * S) + sinf(c * 1.8f) * 4 * S;
        p->vy += ((there ? -6 : -46) * S - p->vy) * dt * 2; p->vx += (steer - p->vx) * dt * 2;
        p->x += p->vx * dt; p->y += p->vy * dt;
        if (fabsf(p->vx) > 6 * S) p->dir = p->vx < 0 ? -1 : 1;
        q->foot[0] = (V2){ -3 + sinf(c * 4) * 2, 1 }; q->foot[1] = (V2){ 3 + sinf(c * 4 + 1) * 2, 1 }; q->looky = 1; q->lookx = 1; q->eyes = EYE_HAPPY;
        if ((there && fabsf(p->goalx - p->x) < 8 * S) || p->y < monitor_at(w, p->x, p->y).y0 + 20 * S || t > 45) pop(p);
        return;
    }
    case A_HOLE_IN: {
        float u = clampf((t - .3f) / .6f, 0, 1);
        p->holew = 13 * clampf(t / .25f, 0, 1) * clampf((d - t) / .2f, 0, 1);
        p->clip = t > .45f; p->sink = u < .35f ? -sinf(u / .35f * PI) * 8 : (u - .35f) / .65f * 56;
        hands(q, 9, -24, -9, -24); q->eyes = u > 0 ? EYE_HAPPY : EYE_OPEN; q->looky = 1;
        carry_loot(p);
        if (t >= d) { p->loot_now = LOOT_EMPTY; pet_start(p, A_AWAY); p->hidden = true; }
        return;
    }
    case A_AWAY: {
        if (p->at_home || p->leaving || t < d) return;
        const Ledge *l = floor_at(w, p->x, p->y); Area r;
        if (!l) return;
        if (p->suit) { p->at = *l; p->on = 0; p->y = l->y; pet_start(p, A_SUIT); return; }
        if (rnd(p, 0, 1) < .5f) { const Ledge *o = pick_ledge(p, w, 0); if (o) l = o; }
        p->at = *l; p->on = l->id; p->y = l->y;
        if (l->id && w->window(l->id, &r)) { p->onx = r.x0; p->ony = r.y0; }
        p->x = keep_on(p, l->id || rnd(p, 0, 1) < .5f ? rnd(p, l->x0, l->x1) : p->x, 18);
        p->hidden = false; pet_start(p, A_HOLE_OUT);
        return;
    }
    case A_HOLE_OUT: {                                  // coast clear?
        float u = t < .3f ? 0 : t < .5f ? (t - .3f) / .2f * .67f : t < 1.5f ? .67f : clampf(.67f + (t - 1.5f) / .25f * .33f, 0, 1);
        p->holew = 13 * clampf(t / .25f, 0, 1) * clampf((d - t) / .2f, 0, 1);
        p->clip = t < 1.95f; p->sink = 52 * (1 - u) - (t > 1.5f && t < 2 ? sinf((t - 1.5f) / .5f * PI) * 8 : 0);
        q->lookx = t < .85f ? 1 : t < 1.2f ? -1 : 0;
        if (t > 1.5f) { hands(q, 9, -20, -9, -20); q->eyes = EYE_HAPPY; }
        break;
    }

    // ---- quiet ----
    case A_SIT:
        sit_down(p, p->on != 0, 1.5f);
        if (cursor_near(p, w, 170)) look_at(p, w->cx, w->cy); else q->lookx = 1 - (int)(t * .5f) % 3;
        break;
    case A_SLEEP: {
        float b = sinf(c * 1.5f);
        q->hip = (V2){ -5, -6 }; q->squash = 1.2f + b * .7f; q->head = (V2){ 7, b > .2f ? 8 : 9 }; q->eyes = EYE_SLEEP; q->ears = EAR_FLAT;
        q->foot[0] = (V2){ -8, 0 }; q->foot[1] = (V2){ -2, 0 }; hands(q, 8, -2, 3, -2);
        if (every(p, 1.9f, dt)) emit(p, ART_Z, 13, -19, 5, -9, 0, 1.8f);
        break;
    }
    case A_SCRATCH: { float s = sinf(c * 30); q->hand[0] = (V2){ 10, -23 + s * 2 }; q->hands_front = true; q->head.x = 1 + (s > 0); q->eyes = EYE_HAPPY; q->lean = -1; break; }
    case A_STRETCH: {
        float u = sinf(k * PI);
        hands(q, 5 + u * 3, -12 - u * 18, -5 - u * 3, -12 - u * 18); q->squash = -u * 1.4f; q->hip.y = -9 - u * 2; q->eyes = EYE_BLINK; q->mouth = u > .3f ? MOUTH_O : 0;
        break;
    }
    case A_SNEEZE:
        if (t < .8f) { q->head = (V2){ -t * 3, -t * 1.5f }; q->eyes = EYE_SQUINT; q->mouth = MOUTH_O; q->hand[0] = (V2){ 7, -16 }; }
        else {
            float u = clampf((t - .8f) / .35f, 0, 1);
            if (!p->step) { p->step = 1; p->sfx(SFX_SNEEZE); for (int i = 0; i < 3; i++) emit(p, ART_PUFF2, 14, -18 + i * 2, 40 + i * 12, -6 + i * 6, 0, .45f); }
            q->head = (V2){ 4 * (1 - u), 4 * (1 - u) }; q->squash = 2 * (1 - u); q->eyes = u < 1 ? EYE_SQUINT : EYE_WIDE; q->ears = u < 1 ? EAR_FLAT : EAR_UP;
            p->x = keep_on(p, p->x - p->dir * 32 * S * dt * (1 - u), 8);
        }
        break;
    case A_LAPTOP: {
        bool rest = fmodf(t, 7) > 5.4f; float s = rest ? 0 : sinf(c * 24);
        sit_down(p, false, 0);
        hands(q, 10, -5 + s, 7, -5 - s); q->hands_front = true; q->hip.x = -3; q->head.y = rest ? 0 : 2;
        q->lookx = rest ? cursor_side(p, w) : 1; q->looky = rest ? 0 : 1;
        front(p, ART_LAPTOP, 15, 0);
        front(p, ART_GLASSES, roundf(q->hip.x) + 1, roundf(q->hip.y - 4 + q->squash * .6f + q->head.y) - 5);
        if (every(p, 7, dt)) bubble(p, rnd(p, 0, 1) < .5f ? ART_SYM_BULB : ART_SYM_X, 1.5f);
        break;
    }
    case A_CAMP:
        sit_down(p, false, 0);
        back(p, ART_TENT, -18, 0); front(p, (int)(c * 6) & 1 ? ART_FIRE1 : ART_FIRE2, 24, 0); front(p, ART_MALLOW, 15, sinf(c) > .6f ? -6 : -7);
        q->hand[0] = (V2){ 10, -8 }; q->hands_front = true; q->lookx = 1; q->eyes = fmodf(t, 11) > 8 ? EYE_HAPPY : EYE_OPEN;
        if (every(p, .8f, dt)) emit(p, ART_PUFF2, 24 + rnd(p, -2, 2), -12, rnd(p, -3, 3), -14, 0, 1.1f);
        break;
    case A_FISH: {
        bool bite = t > d - 1.6f; float tug = bite ? sinf(c * 34) * 2 : 0, drop = 34 + sinf(c * 1.4f) * 2 + tug, tip = bite ? -17 : -20;
        sit_down(p, true, .8f); hands(q, 9, -10, 7, -8); q->hands_front = true; q->lookx = 1; q->looky = 1;
        if (p->step == 1) drop = clampf(34 - (t - (d - .6f)) * 90, -20, 34);
        thread(p, 8, -8, 24, tip, WOOD); thread(p, 24, tip, 24 + tug * .5f, drop, STRING);
        if (bite) q->eyes = EYE_WIDE;
        if (p->step == 0) {
            front(p, ART_BOBBER, 24 + tug * .5f, drop + 3);
            if (bite && p->bubble_t <= 0) { bubble(p, ART_SYM_BANG, 1); p->sfx(SFX_PLOP); }
            if (t > d - .6f) { p->step = 1; p->prize = rnd(p, 0, 1) < .5f ? -1 : rnd(p, 0, 1) < .5f ? LOOT_BOOT : loot_pick(p); }
        } else front(p, p->prize < 0 ? ART_FISH : thing_art(p->prize), 24, drop + 9);
        if (t < d) return;
        if (p->prize < 0) { p->eating = SNACK_NONE; pet_start(p, A_EAT); } else { p->loot_now = p->prize; pet_start(p, A_SHOW); }
        return;
    }

    // ---- trouble ----
    case A_SWEEP: {
        float s = sinf(c * 7);
        hands(q, 9 + s * 2, -12, 8 + s * 2, -8); q->hands_front = true; q->lean = 1 + s * .6f; q->lookx = 1; q->looky = 1;
        front(p, ART_BROOM, 11 + s * 3, 0);
        if (every(p, .9f, dt)) emit(p, ART_PUFF2, 18, -1, 12, -4, 0, .6f);
        if (p->step >= 10) {                            // you were staring. he was cleaning all along, honest
            int side = cursor_side(p, w);
            q->mouth = MOUTH_WHISTLE; q->looky = 0; q->lookx = fmodf(t, 1.6f) < .5f ? side : -side;
            if (every(p, .55f, dt)) emit(p, (int)(t * 1.8f) & 1 ? ART_NOTE1 : ART_NOTE2, 12, -24, rnd(p, 6, 14), -16, 0, 1.1f);
        } else p->x = keep_on(p, p->x + p->dir * 7 * S * dt, 10);
        break;
    }
    case A_KNOCK:                                       // anybody home?
        q->hip.y = -6; q->squash = 1; q->lean = 2; q->looky = 1; q->lookx = 1; q->head = (V2){ 2, 3 };
        if (t < 1.1f) {
            q->hand[0] = (V2){ 12, t < .84f ? -7 + fmodf(t, .28f) / .28f * 6 : -5 }; q->hands_front = true;
            if (p->step < 3 && t > .24f + p->step * .28f) { if (!p->step) p->sfx(SFX_KNOCK); p->step++; emit(p, ART_PUFF2, 13, 0, rnd(p, -10, 10), -8, 0, .25f); }
        } else if (t < 2.5f) {
            q->head = (V2){ 5, 8 }; q->eyes = EYE_BLINK; q->hand[0] = (V2){ 12, -1 };
            if (t > 2.1f && p->step == 3) {
                p->step = 4;
                if (rnd(p, 0, 1) < .55f) { p->step = 5; p->sfx(SFX_KNOCK); for (int i = 0; i < 3; i++) emit(p, ART_PUFF2, 6 + i * 5, 0, rnd(p, -8, 8), -12, 0, .35f); }
            }
        } else {
            q->head = (V2){0}; q->looky = 0; q->hip.y = -9; q->lean = 0;
            if (p->step == 5) { q->eyes = EYE_WIDE; hop(q, clampf((t - 2.5f) / .4f, 0, 1)); if (p->bubble_t <= 0) bubble(p, ART_SYM_BANG, .9f); }
            else { hands(q, 9, -15, -9, -15); if (p->bubble_t <= 0) bubble(p, ART_SYM_WHAT, .9f); }
        }
        if (t >= d && p->step == 5) { walk_to(p, p->x - p->dir * 130 * S, A_IDLE, true); return; }
        break;
    case A_PEEK: {                                      // you can't see him
        bool danger = cursor_near(p, w, 70);
        float want = t < .4f || t > d - .4f ? 0 : danger ? 52 : fmodf(t, 3.2f) < 1.9f ? 17 : 52;
        if (p->step == 0) { p->aux = 0; p->step = 1; }
        p->aux += clampf(want - p->aux, -130 * dt, 190 * dt); p->sink = p->aux; p->clip = p->sink > 1;
        if (p->aux > 46) {                              // shuffle along while out of sight
            if (p->step == 1) { p->step = 2; p->tx = keep_on(p, p->x + rnd(p, -46, 46) * S, 12); }
            p->x += clampf(p->tx - p->x, -70 * S * dt, 70 * S * dt);
        } else if (p->aux < 30) p->step = 1;
        look_at(p, w->cx, w->cy); q->eyes = danger ? EYE_WIDE : fmodf(t, 3.2f) > 1 ? EYE_SLY : EYE_OPEN; q->head.y = 0; q->squash = 0;
        if (p->sink > 10 && p->sink < 32) { front(p, ART_PAW, -11, 1); front(p, ART_PAW, 12, 1); }
        break;
    }
    case A_BOX: {                                       // nothing to see here
        if (t < .5f) { q->looky = -1; hands(q, 9, -28, -9, -28); front(p, ART_BOX, 0, -31 + t * 12); return; }
        if (t < .65f) {
            if (!p->step) { p->step = 1; p->tx = keep_on(p, p->x + rnd(p, 70, 220) * S * (rnd(p, 0, 1) < .5f ? -1 : 1), 16); }
            q->hip.y = -6; q->squash = 2; q->head.y = 5; front(p, ART_BOX, 0, -25 + (t - .5f) * 160); return;
        }
        if (t < d - .9f) {
            bool seen = cursor_near(p, w, 105), go = !seen && fmodf(t, 4) < 2.6f && fabsf(p->tx - p->x) > 2 * S;
            p->inbox = true; p->vx = go ? 1 : 0;
            if (go) { p->dir = p->tx < p->x ? -1 : 1; p->phase += dt * 6; p->x += p->dir * 17 * S * dt; q->lookx = 1; }
            else { look_at(p, w->cx, w->cy); if (!seen) q->lookx = sinf(t * 1.7f) > 0 ? 1 : -1; }
            if (seen && p->step == 1) { p->step = 2; p->sfx(SFX_ALERT); bubble(p, ART_SYM_BANG, .8f); }
            return;
        }
        p->inbox = false; p->vx = 0; hands(q, 9, -28, -9, -28); q->lookx = sinf(t * 9) > 0 ? 1 : -1; front(p, ART_BOX, 0, -31);
        break;
    }
    case A_DANCE: {                                     // 132 beats per minute, like the tune
        const float beat = t / .4545f; int b = (int)beat, odd = b & 1; float u = beat - b;
        back(p, ART_BOOMBOX, -22, u < .25f ? -1 : 0); q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE;
        q->hip.y = -9 + sinf(u * PI) * 2; q->head = (V2){ odd ? 1.5f : -1.5f, u < .4f ? 1 : 0 }; q->lean = odd ? 1.5f : -1.5f;
        switch (b / 4 & 3) {
        case 0: hands(q, 9, odd ? -18 : -10, -9, odd ? -10 : -18); break;
        case 1: hands(q, 8, -30, -8, -30); q->foot[odd].y = -3; break;
        case 2: hands(q, odd ? 11 : 4, -13, odd ? 2 : -9, -13); q->hands_front = true; q->foot[1].x = odd ? 6 : 3; break;
        default: hands(q, 8, -28, -8, -28); if (b % 4 < 2) { float v = (beat - (b - b % 4)) / 2; hop(q, v); q->rot = v * 2 * PI; }
        }
        if (every(p, .4545f, dt)) emit(p, odd ? ART_NOTE1 : ART_NOTE2, -22 + rnd(p, -6, 6), -14, rnd(p, -8, 8), -20, 0, 1.1f);
        break;
    }
    case A_RUMMAGE: {                                   // head first, dignity second
        float u = fminf(clampf(t / .25f, 0, 1), clampf((d - t) / .2f, 0, 1)), s = sinf(c * 22);
        q->rot = PI * u; p->clip = t > .12f; p->sink = 8 * u; q->squash = -.5f;
        q->foot[0] = (V2){ -4 + s * 2.5f, 1 + s * 2 }; q->foot[1] = (V2){ 4 + s * 2, 1 - s * 2 };
        if (every(p, .14f, dt)) emit(p, rnd(p, 0, 1) < .5f ? ART_CRUMB : ART_PUFF2, rnd(p, -6, 6), -2, rnd(p, -34, 34), rnd(p, -60, -30), 190, .6f);
        if (t >= d) { p->loot_now = loot_pick(p); p->loot_cool = rnd(p, 420, 900) / (p->mischief == MENACE ? 2 : 1); pet_start(p, A_SHOW); }
        return;
    }
    case A_SHOW:
        if (p->loot_now < 0) break;
        q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE; hop(q, clampf(t / .3f, 0, 1)); carry_loot(p);
        if (every(p, .17f, dt) && t < 1) emit(p, ART_STAR, rnd(p, -15, 17), rnd(p, -52, -38), 0, -4, 0, .35f);
        if (t >= d) { p->sneak = true; walk_to(p, p->x + (rnd(p, 0, 1) < .5f ? -1 : 1) * rnd(p, 45, 110) * S, A_HOLE_IN, false); }
        return;
    case A_CHASE: {
        float dx = w->cx - p->x;
        p->dir = dx < 0 ? -1 : 1; run(p, dt); p->x = keep_on(p, p->x, 8);
        if (fabsf(dx) < 34 * S) { pet_start(p, A_POUNCE); return; }
        if (t < d) return;
        break;
    }
    case A_POUNCE:                                      // wiggle wiggle
        crouch(q); q->head = (V2){ 3, 4 }; q->lean = sinf(t * 26) * 1.2f; q->looky = 0; q->eyes = EYE_WIDE; hands(q, 9, -2, 5, -2);
        p->dir = w->cx < p->x ? -1 : 1;
        if (t >= d) {
            float h = clampf(p->y - w->cy - 24 * S, 10 * S, 70 * S), vy = sqrtf(2 * G * S * h), vx = (w->cx - p->x) / (vy / (G * S));
            p->goalx = 0; fall(p, clampf(vx, -200 * S, 200 * S), -vy); p->snatch = true; p->loot_now = LOOT_EMPTY; p->sfx(SFX_SWISH);
        }
        return;
    case A_PAWS:                                        // he was so sure
        if (p->loot_now < 0) p->loot_now = LOOT_EMPTY;
        hands(q, 6, -13, 2, -13); q->hands_front = true; q->head.y = 1; q->looky = t < 1.3f; q->lookx = t < 1.3f ? 1 : cursor_side(p, w); q->eyes = t < 1.3f ? EYE_OPEN : EYE_SAD;
        break;
    case A_HEIST: {                                     // you poked him three times. fair is fair
        float dx = w->cx - p->x, h = p->y - w->cy - 20 * S;
        p->dir = dx < 0 ? -1 : 1;
        if (t < .6f) { float s = sinf(c * 18) * 2; q->eyes = EYE_SLY; q->lookx = 1; hands(q, 5 + s, -13, 3 - s, -12); q->hands_front = true; return; }
        if (fabsf(dx) > 20 * S && t < d) { run(p, dt); p->x = keep_on(p, p->x, 8); return; }
        if (h > 150 * S || fabsf(dx) > 60 * S) { pet_start(p, A_PAWS); return; }
        float vy = sqrtf(2 * G * S * clampf(h, 14 * S, 150 * S));
        p->goalx = 0; fall(p, dx / (vy / (G * S)), -vy); p->snatch = true; p->loot_now = LOOT_EMPTY; p->sfx(SFX_SWISH);
        return;
    }

    case A_TAIL: {                                      // wait. what is that
        if (t < .7f) { q->lookx = -1; q->eyes = EYE_WIDE; q->head.x = -2; break; }
        if (t < 2.5f) { float u = (t - .7f) / 1.8f; q->rot = u * 4 * PI; q->hip.y = -8; hands(q, -6, -6, -9, -8); q->eyes = EYE_WIDE; q->lookx = -1; break; }
        q->eyes = EYE_DIZZY; q->head.x = sinf(t * 7) * 2; q->mouth = MOUTH_O;
        if (p->step == 0) { p->step = 1; bubble(p, ART_SYM_DOTS, 1); }
        break;
    }
    case A_BOW: {                                       // thank you, thank you
        float u = sinf(clampf((t - .3f) / 1.2f, 0, 1) * PI);
        p->dir = w->cx < p->x ? -1 : 1;
        q->head = (V2){ 3 * u, 6 * u }; q->lean = 3 * u; hands(q, 8, -6 + 2 * u, -10 - 2 * u, -10 + 4 * u); q->eyes = u > .3f ? EYE_HAPPY : EYE_OPEN; q->mouth = MOUTH_SMILE;
        if (t > 1.2f && !p->step) { p->step = 1; emit(p, ART_HEART, 0, -38, 0, -14, 0, 1); }
        break;
    }

    // ---- snacks ----
    case A_PICK:
        if (!p->snack || fabsf(p->snackx - p->x) > 20 * S) break;
        if (p->snackx != p->x) p->dir = p->snackx < p->x ? -1 : 1;
        crouch(q); q->head.y = 3; hands(q, 9, -2, 7, -2);
        if (t >= d) { p->eating = p->snack; p->snack = SNACK_NONE; pet_start(p, p->eating == SNACK_COTTON && p->cotton ? A_EAT : A_WASH); }
        return;
    case A_WASH: {                                      // raccoons wash their food. all of it
        float m = sinf(c * 15) * 2; bool melt = p->eating == SNACK_COTTON;
        crouch(q); q->lean = 2; q->head = (V2){ 1, 2 }; hands(q, 14 + m, -6, 11 + m, -6);
        if (!melt || t < 1) hold(p, snack_art(p->eating), 13 + m, -3); else if (t < 1.5f) hold(p, ART_COTTON_S, 13 + m, -3);
        front(p, ART_BOWL, 14, 0);
        if (every(p, .75f, dt) || !p->step) { p->step = 1; p->sfx(SFX_SPLASH); for (int i = 0; i < 2; i++) emit(p, ART_SWEAT, 14 + rnd(p, -5, 5), -6, rnd(p, -22, 22), rnd(p, -50, -25), 190, .5f); }
        if (t < d) return;
        if (melt) { p->eating = SNACK_NONE; p->cotton++; pet_start(p, A_GONE); } else pet_start(p, A_EAT);
        return;
    }
    case A_EAT: {
        bool hug = p->eating == SNACK_COTTON, bite = fmodf(t, .3f) < .15f, left = t < d * .8f;
        hands(q, 9, -14, 4, -13); q->hands_front = true; q->head.y = bite; q->mouth = bite ? MOUTH_CHEW : MOUTH_O;
        q->eyes = hug ? EYE_SLY : EYE_HAPPY; if (hug) q->lookx = sinf(t * 5) > 0 ? 1 : -1;
        if (left) hold(p, p->eating ? snack_art(p->eating) : ART_FISH, 10, -11);
        if (left && every(p, .6f, dt)) { p->sfx(SFX_MUNCH); emit(p, ART_CRUMB, 9, -15, rnd(p, -16, 16), -20, 190, .5f); }
        if (t >= d) emit(p, ART_HEART, 2, -38, 0, -16, 0, 1.2f);
        break;
    }
    case A_GONE:                                        // ...
        crouch(q); front(p, ART_BOWL, 14, 0); q->hip.y = -7; q->squash = 1;
        if (t < 1.4f) { hands(q, 13, -8, 10, -8); q->head.y = 3; q->eyes = t > .7f ? EYE_WIDE : EYE_OPEN; }
        else {
            hands(q, 7, -13, 2, -13); q->head.y = 2; q->ears = EAR_FLAT; q->eyes = t > 2 ? EYE_SAD : EYE_OPEN; q->looky = t < 3; q->lookx = 0;
            if (!p->step) { p->step = 1; bubble(p, ART_SYM_DOTS, 2.6f); p->sfx(SFX_SAD); }
        }
        break;

    // ---- nobody will believe you ----
    case A_TINY: {
        float u = t < 1 ? 0 : t < 3.8f ? clampf((t - 1) * 2, 0, 1) : clampf(1 - (t - 3.8f) * 2, 0, 1);
        q->hands_front = true; q->lean = 1; hands(q, 14, -9 - u * 9, 11, -9 - u * 9);
        if (u > 0) hold(p, ART_TINY, 14, -8 - u * 11);
        front(p, ART_SACK, 15, 0);
        q->lookx = t > 2.6f && t < 3.6f ? 0 : 1; q->looky = u == 0; q->eyes = t > 1.5f && t < 2.4f ? EYE_WIDE : EYE_OPEN;
        if (t > 2 && !p->step) { p->step = 1; bubble(p, ART_SYM_DOTS, 1.5f); }
        break;
    }
    case A_PIGEON: {
        float in = clampf(1 - t / 1.4f, 0, 1), out = clampf((t - d) / 1.2f + 1, 0, 1), away = in + out;
        p->hat_over = away > 0 ? HAT_NONE : HAT_PIGEON;
        if (away > 0) front(p, ART_PIGEON, 2 + (in > 0 ? -52 * in : 60 * out), -32 - away * 46 + sinf(c * 20) * 1.5f);
        else if ((p->step == 0) || (p->step == 1 && t > d * .55f)) { p->step++; p->sfx(SFX_COO); }
        if (away == 0 && p->step == 2 && t > d * .6f) { p->step = 3; emit(p, ART_CRUMB, 4, -40, 6, 0, 260, 1.2f); }   // a gift, from the pigeon
        q->looky = -1;
        if (p->step == 3 && t < d * .6f + .9f) { q->looky = 1; q->lookx = 1; q->head.y = 1; } q->eyes = in > 0 || fmodf(t, 6) > 4.5f ? EYE_WIDE : EYE_OPEN; q->squash = 0; q->head.y = 0;     // don't. move.
        if (t >= d) { p->hat_over = -1; p->got_hat(HAT_PIGEON); }
        break;
    }
    case A_UFO:
        q->eyes = EYE_WIDE; q->looky = -1;
        if (t < 1.4f) { front(p, ART_UFO, 0, -64 - (1 - t / 1.4f) * 40); return; }
        if (t < 3.4f) {
            float u = clampf((t - 1.8f) / 1.6f, 0, 1);
            p->beam = true; front(p, ART_UFO, 0, -64 + sinf(c * 5)); p->sink = -u * 52; q->rot = u * 2.4f; q->mouth = MOUTH_O; hands(q, 9, -22, -9, -22);
            return;
        }
        if (!p->step) { p->step = 1; p->beam = false; p->on = OFF; p->hidden = true; }
        if (t < d) return;
        p->hidden = false; p->y = monitor_at(w, p->x, p->y).y0 + 10 * S; p->loot_now = LOOT_MOON; p->goalx = 0; fall(p, 0, 0);
        return;
    case A_REFUND: {                                    // he thought better of it. then he thought again
        if (p->step == 0) { p->step = 1; p->prize = loot_pick(p); }
        const char *a = thing_art(p->prize);
        if (t < 1.6f) { carry(p, a); q->eyes = EYE_SAD; return; }
        if (p->step == 1) { p->step = 2; p->side = p->dir; p->aux = p->x / S + 14 * p->dir; }
        float there = p->aux - p->x / S, far = fabsf(there);
        front(p, a, there * p->dir, 0); front(p, ART_RECEIPT, (there + 12 * p->side) * p->dir, 0);
        if (t < 2.6f) { crouch(q); hands(q, 12, -3, 9, -3); return; }
        if (p->step == 2) {
            p->dir = -p->side; walk(p, dt);
            if (far > 58 || p->x != keep_on(p, p->x, 10)) { p->x = keep_on(p, p->x, 10); p->step = 3; p->t = 10; }
            return;
        }
        if (t < 11.4f) { q->lookx = t > 10.5f ? -1 : 1; if (t > 10.9f) { p->dir = p->side; q->eyes = EYE_SLY; q->lookx = 1; } return; }
        p->dir = p->side; run(p, dt);
        if (there * p->side < 10 || t > 16) { p->loot_now = p->prize; pet_start(p, A_SHOW); }
        return;
    }
    case A_SUIT: {                                      // late for something
        const Ledge *f = floor_at(w, p->x, p->y); if (!f) return;
        p->hidden = false; p->hat_over = HAT_TOP; p->y = f->y;
        if (!p->step) { p->step = 1; p->dir = rnd(p, 0, 1) < .5f ? -1 : 1; p->x = p->dir > 0 ? f->x0 - 30 * S : f->x1 + 30 * S; }
        stride(p, dt, 42, 12); q->mouth = MOUTH_FLAT; hold(p, ART_BRIEFCASE, -5 - 2 * sinf(p->phase), -2);
        if (p->dir > 0 ? p->x > f->x1 + 30 * S : p->x < f->x0 - 30 * S) { p->hat_over = -1; p->suit = false; p->x = (f->x0 + f->x1) / 2; pet_start(p, A_AWAY); p->hidden = true; }
        return;
    }
    // ---- winter ----
    case A_SNOWLOOK:                                    // it's snowing. it's SNOWING
        if (t < 2.5f) { q->looky = -1; q->lookx = 1; q->head.y = -1; q->eyes = EYE_WIDE; hands(q, 6, -14 - sinf(c * 6) * 3, -6, -14 - cosf(c * 6) * 3); }
        else {
            q->eyes = EYE_HAPPY; q->mouth = MOUTH_O; hands(q, 6, -20, -6, -20); q->looky = -1;
            if (every(p, .5f, dt)) emit(p, ART_FLAKE2, rnd(p, -4, 4), -40, 0, 8, 0, .6f);
        }
        break;
    case A_SNOWMAN: {
        const char *man = ART_SNOWMAN;
        if (t < 3) {                                    // rolls the first ball along, and it grows
            stride(p, dt, 10, 9); q->lean = 2; hands(q, 11, -7, 10, -6); q->hands_front = true; q->eyes = EYE_SQUINT;
            p->x = keep_on(p, p->x, 30);
            front(p, t < 1 ? ART_SNOWBALL_S : t < 2 ? ART_SNOWBALL_M : ART_SNOWBALL, 13, 0);
            if (every(p, .4f, dt)) emit(p, ART_FLAKE3, 14, -1, -8, -14, 80, .4f);
        } else if (t < 7) {                             // the base, the body, then the head and the arms
            int from = t < 4 ? 18 : t < 5 ? 9 : 0;
            for (int i = 0; i < from; i++) man = strchr(man, '\n') + 1;
            back(p, man, 22, 0);
            q->hands_front = true; q->lookx = 1;
            if (t < 5) { hands(q, 10, -14 - sinf(c * 9) * 2, 8, -12); q->eyes = EYE_HAPPY; if (every(p, .4f, dt)) emit(p, ART_FLAKE2, 14, -10, 10, -20, 80, .5f); }
            else { hands(q, 9, -26, -5, -10); q->looky = -1; if (t < 6) hold(p, ART_CARROT, 12, -26); }
        } else {                                        // steps back to admire it
            back(p, man, 22, 0);
            if (!p->step) { p->step = 1; p->sfx(SFX_TADA); for (int i = 0; i < 3; i++) emit(p, ART_STAR, 18 + i * 6, -34, (i - 1) * 8, -14, 0, .8f); }
            q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE; hands(q, 7, -18, -7, -18); q->lookx = 1;
        }
        if (t < d) return;
        sky_snowman(p->on, p->x + p->dir * 22 * S, p->y, p->dir < 0);   // it stays when he goes
        break;
    }
    case A_SKATE: {
        if (!p->step) { p->step = 1; p->aux = p->x; sky_ice(p->on, p->x - 60 * S, p->x + 60 * S, p->y, d + 1); }
        float u = t / 4 * 2 * PI, s = sinf(c * 5);
        p->dir = cosf(u) >= 0 ? 1 : -1; p->x = keep_on(p, p->aux + sinf(u) * 50 * S, 8);
        q->foot[0] = (V2){ -4 + s * 2, -1 }; q->foot[1] = (V2){ 4 - s * 2, -2 - fmaxf(0, s) * 2 };   // up a pixel: the blades rest on the window, not in it
        q->lean = 2; hands(q, 10, -12 + s, -9, -11 - s); q->eyes = EYE_HAPPY; q->lookx = 1;
        front(p, ART_SKATE, q->foot[0].x, 0); front(p, ART_SKATE, q->foot[1].x + 1, q->foot[1].y + 1);
        if (every(p, .25f, dt)) emit(p, ART_FLAKE3, -6, -1, -20, -6, 40, .5f);
        break;
    }
    case A_SNOWBALL:                                    // you were asking for it
        q->lookx = 1; q->looky = w->cy < p->y - 30 * S ? -1 : 0;
        if (t < 1.5f) { crouch(q); hands(q, 10, -3, 8, -3); q->eyes = EYE_SLY; if (every(p, .3f, dt)) emit(p, ART_FLAKE3, 10, -2, 12, -18, 100, .4f); }
        else if (t < 2.4f) { hands(q, -6, -22, 6, -10); q->eyes = EYE_SLY; q->lean = -2; hold(p, ART_SNOWBALL, -6, -22); }
        else if (t < 2.6f) {
            hands(q, 12, -18, -6, -8); q->lean = 3;
            if (!p->step) { p->step = 1; p->sfx(SFX_SWISH); sky_throw(p->x + p->dir * 12 * S, p->y - 22 * S, w->cx, w->cy); }
        } else {
            bool hit = t > 3.15f;
            if (hit && p->step == 1) { p->step = 2; p->sfx(SFX_PLOP); }
            q->eyes = hit ? EYE_HAPPY : EYE_WIDE; q->mouth = hit ? MOUTH_SMILE : MOUTH_O; hands(q, 7, -9, -6, -8);
        }
        break;
    case A_SLED: {                                      // wheee
        sit_down(p, false, 0); q->hip = (V2){ -2, -9 }; q->foot[0] = (V2){ 6, -3 }; q->foot[1] = (V2){ 9, -3 };   // sled and all sit on the window top
        hands(q, 9, -11, 7, -10); q->hands_front = true; q->ears = EAR_FLAT; q->eyes = EYE_HAPPY; q->mouth = MOUTH_O; q->lean = -1;
        front(p, ART_SLED, 0, 0);
        if (every(p, .12f, dt)) emit(p, ART_FLAKE3, -12, 1, -30, -14, 80, .5f);
        float v = fminf(t * 140, 110) * S;
        p->x += p->dir * v * dt;
        if (p->x > p->at.x0 + 10 * S && p->x < p->at.x1 - 10 * S && t < 20) return;
        p->x = keep_on(p, p->x, 10);
        break;
    }
    case A_COCOA: {
        sit_down(p, false, 0); q->hands_front = true;
        bool sip = fmodf(t, 5) > 4;
        hands(q, 8, sip ? -16 : -9, 6, sip ? -15 : -8); q->eyes = sip ? EYE_BLINK : EYE_HAPPY; q->head.y = sip ? 1 : 0;
        hold(p, ART_COCOA, 10, sip ? -13 : -6);
        front(p, ART_BLANKET, 1, 0);
        if (every(p, .6f, dt)) emit(p, ART_PUFF2, 11, sip ? -24 : -17, 0, -10, 0, 1.1f);
        break;
    }

    // ---- hobbies ----
    case A_KNIT: {
        sit_down(p, false, 0); q->hands_front = true; float s = sinf(c * 14);
        bool done = k > .9f;
        hands(q, 9 + (done ? 0 : s), -9, 6 - (done ? 0 : s), -9); q->looky = done ? 0 : 1; q->lookx = 1; q->head.y = done ? 0 : 1;
        front(p, ART_NEEDLES, 8, -6);
        front(p, k < .35f ? ART_KNIT1 : k < .7f ? ART_KNIT2 : ART_KNIT3, 8, k < .35f ? -4 : k < .7f ? -2 : 1);
        front(p, ART_YARN, 22, 0); thread(p, 9, -7, 20, -2, accent_colour(p->look.accent));
        if (done) q->eyes = EYE_HAPPY;
        break;
    }
    case A_READ: {
        sit_down(p, false, 0); q->hands_front = true; q->looky = 1; q->lookx = 1; q->head.y = 1;
        bool turn = fmodf(t, 6) > 5.6f;
        if (turn && p->step != (int)(t / 6) + 1) { p->step = (int)(t / 6) + 1; p->sfx(SFX_CLICK); }
        hands(q, 11, turn ? -12 : -8, 4, -8);
        front(p, ART_BOOK, 9, -3);
        front(p, ART_GLASSES, roundf(q->hip.x) + 1, roundf(q->hip.y - 4 + q->squash * .6f + q->head.y) - 5);
        if (every(p, 17, dt)) bubble(p, rnd(p, 0, 1) < .5f ? ART_SYM_BANG : ART_SYM_HEART, 1.2f);
        break;
    }
    case A_PAINT: {
        float s = sinf(c * 6); bool done = k > .85f;
        if (!done) { hands(q, 15 + s * 2, -22 + cosf(c * 6) * 3, -6, -10); hold(p, ART_BRUSH, 16 + s * 2, -20 + cosf(c * 6) * 3); }
        else { hands(q, 7, -18, -7, -18); q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE; }
        q->lookx = 1;
        back(p, ART_PALETTE, -9, -8);
        back(p, easel(k / .85f), 26, 0);
        break;
    }
    case A_GUITAR: {
        sit_down(p, false, .5f); q->hands_front = true;
        float s = sinf(c * 16);
        hands(q, 5, -9 + s * 2, 13, -18); q->eyes = fmodf(t, 4) > 2 ? EYE_HAPPY : EYE_BLINK; q->mouth = MOUTH_SMILE; q->head.x = sinf(c * 4) > 0;
        front(p, ART_GUITAR, 9, -2);
        if (every(p, 2.2f, dt)) p->sfx(SFX_STRUM);
        if (every(p, .5f, dt)) emit(p, (int)(t * 2) & 1 ? ART_NOTE1 : ART_NOTE2, 14, -24, 10, -18, 0, 1.1f);
        break;
    }
    case A_SCOPE: {                                     // only at night
        back(p, ART_SCOPE, 18, 0);
        hands(q, 12, -18, 10, -14); q->hands_front = true;
        bool look = fmodf(t, 6) < 4.5f;
        q->head = look ? (V2){ 3, 2 } : (V2){ 0, 0 }; q->lean = look ? 3 : 1; q->eyes = look ? EYE_SQUINT : EYE_WIDE; q->looky = -1; q->lookx = 1;
        if (every(p, 11, dt)) bubble(p, rnd(p, 0, 1) < .6f ? ART_STAR : ART_SYM_BANG, 1.4f);
        break;
    }

    case A_TWIN: {
        Pet *o = p->other;
        float gap = o ? fabsf(o->x - p->x) / S : 999;
        if (p->visitor) {
            const Ledge *f = floor_at(w, p->x, p->y); if (!f) return;
            p->y = f->y;
            if (p->step == 0 && o && o->act == A_TWIN && gap < 34) { p->step = 1; p->t = 0; }
            if (p->step == 1) { q->eyes = t > 1 ? EYE_SLY : EYE_WIDE; q->lookx = 1; if (t > .5f && t < .6f) bubble(p, ART_SYM_WHAT, 1.2f); if (t > 3) p->step = 2; return; }
            walk(p, dt);
            if (p->step == 2 && gap < 60) q->lookx = (o->x - p->x) * p->dir > 0 ? 1 : -1;
            if (p->x < f->x0 - 40 * S || p->x > f->x1 + 40 * S) p->hidden = true;
            return;
        }
        if (!o || o->hidden || t >= d) { t = d; break; }
        p->dir = o->x < p->x ? -1 : 1; q->lookx = 1;
        if (o->step == 1) { q->eyes = o->t > 1 ? EYE_SLY : EYE_WIDE; if (o->t > .5f && o->t < .6f) bubble(p, ART_SYM_WHAT, 1.2f); }
        return;
    }

    // ---- games ----
    case A_TEASE: {                                     // the yarn on your cursor
        float bx, by, bvx, bvy;
        if (!p->toy || !sky_toy_at(&bx, &by, &bvx, &bvy)) { t = d; break; }
        if (t >= d) { sky_toy(false, p->look.accent); p->toy = false; break; }   // a minute and a half is plenty: he lets it go
        float dx = (bx - p->x) / S, h = (p->y - by) / S, ax = fabsf(dx), speed = sqrtf(bvx * bvx + bvy * bvy) / S;
        if (p->step == 0 && ax > 3) p->dir = dx < 0 ? -1 : 1;
        look_at(p, bx, by);
        if (p->step == 1) {                             // swat
            float u = (t - p->aux) / .45f;
            hands(q, 11 + sinf(u * PI) * 2, -20 - sinf(u * PI) * 9, 3, -13); q->eyes = EYE_WIDE; q->mouth = MOUTH_O; q->lean = 2;
            q->foot[1].y = -sinf(u * PI) * 2;
            if (u > .4f && !p->side) { p->side = 1; p->sfx(SFX_SWISH); sky_toy_hit(p->dir * rnd(p, 80, 150) * S, -rnd(p, 140, 230) * S); }
            if (u >= 1) { p->step = 0; p->aux = t; }
            return;
        }
        if (p->step == 2) {                             // wiggle wiggle
            crouch(q); q->head = (V2){ 3, 2 }; q->lean = sinf(t * 26) * 1.2f; q->eyes = EYE_WIDE; q->looky = -1; hands(q, 9, -2, 5, -2);
            if (t - p->aux > .55f) {
                float hh = clampf(h - 18, 12, 75) * S, vy = sqrtf(2 * G * S * hh), vx = clampf((bx - p->x) / (vy / (G * S)), -160 * S, 160 * S);
                p->goalx = 0; fall(p, vx, -vy); p->snatch = true; p->loot_now = LOOT_MISSED; p->sfx(SFX_SWISH);
            }
            return;
        }
        if (h < 10 && ax < 14) {                        // you let it touch the ground: his
            sky_toy(false, p->look.accent); p->toy_caught = true; pet_start(p, A_YARN); return;
        }
        if (ax > 42) {                                  // after it
            run(p, dt); float x = keep_on(p, p->x, 8);
            if (x != p->x) { p->x = x; hands(q, 9, -14, -9, -14); q->eyes = EYE_SAD; }
            return;
        }
        bool ready = t - p->aux > .6f;
        if (ready && ax < 22 && h >= 10 && h < 42) { p->step = 1; p->aux = t; p->side = 0; return; }
        if (ready && ax < 36 && h >= 42 && h < 100 && speed < 70) { p->step = 2; p->aux = t; return; }
        crouch(q); q->squash = .9f; q->head.y = 2; q->looky = h > 30 ? -1 : 0; q->eyes = speed > 90 ? EYE_WIDE : EYE_OPEN;
        hands(q, 8, -3, 4, -3);
        if (ax > 16) { p->sneak = true; stride(p, dt, 22, 6); p->sneak = false; crouch(q); q->squash = .9f; p->x = keep_on(p, p->x, 8); }
        return;
    }
    case A_YARN: {                                      // all his
        bool tangled = p->side, caught = tangled && t > 2.6f && t < d - 1;
        float s = sinf(c * 15), u = clampf((t - .2f) / .3f, 0, 1);
        p->toy = false;
        if (t < d - .8f || caught) {                    // flops down on his bum, yarn on his belly, feet going
            float tc = fmodf(t, 1.7f), up = tc < .55f ? sinf(tc / .55f * PI) : 0;   // now and then it goes up in the air
            q->hip = (V2){ -4, -7 + u * 0 }; q->squash = .55f * u; q->head = (V2){ 2, 3 };
            q->foot[0] = (V2){ 6 + s * 2, -2 - fmaxf(s, 0) * 4 }; q->foot[1] = (V2){ 10 - s * 2, -1 - fmaxf(-s, 0) * 4 };
            hands(q, 10, -15 - up * 8 + s, 4, -14 - up * 8 - s); q->hands_front = true; q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE; q->lookx = 1; q->looky = up > .2f ? -1 : 1;
            hold(p, ART_YARN, 8 + s, -10 - up * 16);
            if (caught) {
                float w2 = sinf(c * 9);
                q->eyes = EYE_WIDE; q->mouth = MOUTH_O; q->looky = 1; q->lookx = 0; q->lean = w2 > 0 ? 1 : -1;
                q->foot[0] = (V2){ 5, -1 }; q->foot[1] = (V2){ 9, -1 }; hands(q, 8, -12, 3, -11);
                hold(p, ART_YARN, 7, -8);
                front(p, ART_TANGLE, 2 + w2, -4);
                if (p->step == 0) { p->step = 1; bubble(p, ART_SYM_DOTS, 1.6f); }
            }
            return;
        }
        float v = clampf((t - (d - .8f)) / .8f, 0, 1);  // up again
        q->hip = (V2){ -4 * (1 - v), -7 - 2 * v }; q->squash = .55f * (1 - v);
        if (tangled) { if (p->step == 1) { p->step = 2; p->sfx(SFX_SWISH); for (int i = 0; i < 6; i++) emit(p, ART_FLAKE3, rnd(p, -8, 8), -12, rnd(p, -60, 60), rnd(p, -90, -30), 300, .6f); } hop(q, v); q->eyes = EYE_BLINK; }
        else { q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE; hands(q, 7, -13, 4, -13); q->hands_front = true; hold(p, ART_YARN, 7, -9); if (p->step == 0) { p->step = 1; bubble(p, ART_SYM_HEART, 1.4f); } }
        if (t >= d) { p->toy_caught = false; break; }
        return;
    }
    case A_SHELL: {                                     // three boxes, and he is in one of them
        static const float SL[3] = { -30, 0, 30 };
        float cx = p->shell_cx, bxs[3], bys[3]; bool show[3] = { true, true, true };
        p->dir = 1;
        for (int i = 0; i < 3; i++) { bxs[i] = SL[p->shell_slot[i]]; bys[i] = 0; }
        if (p->step == 0) {                             // boxes come down, he waves, in he goes
            if (fabsf(p->x - cx) > 2 * S && t < 3) { p->dir = cx < p->x ? -1 : 1; stride(p, dt, 60, 12); if ((cx - p->x) * p->dir < 0) p->x = cx; p->aux = t; return; }
            p->x = cx; float u = t - p->aux;
            for (int i = 0; i < 3; i++) { float k2 = clampf((u - i * .12f) / .3f, 0, 1); bys[i] = -50 * (1 - k2) * (1 - k2); if (k2 < 1) show[i] = u > i * .12f; }
            if (u > .2f && u < .5f && p->shell_round == 0 && !p->side) { p->side = 1; p->sfx(SFX_PLOP); }
            if (u < 1.1f) { q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE; hands(q, 10, -26 + sinf(c * 12) * 2, -8, -8); q->lookx = 1; }
            else { float v = clampf((u - 1.1f) / .45f, 0, 1); hop(q, fminf(v * 2, 1)); p->clip = true; p->sink = v < .5f ? 0 : (v - .5f) * 2 * 36; q->eyes = EYE_SLY; }
            if (u > 1.7f) { p->step = 1; p->sink = 36; p->shell_swaps = 3 + 2 * p->shell_round; p->shell_u = 0; p->shell_a = -1; p->side = 0; }
        }
        else if (p->step == 1) {                        // shuffle
            p->clip = true; p->sink = 36;
            float sd = fmaxf(.22f, .5f - .07f * p->shell_round);
            if (p->shell_a < 0) { p->shell_a = (int)rnd(p, 0, 3) % 3; p->shell_b = (p->shell_a + 1 + (int)rnd(p, 0, 2) % 2) % 3; p->shell_u = 0; }
            p->shell_u += dt / sd;
            float u = fminf(p->shell_u, 1), e = u * u * (3 - 2 * u);
            int a = p->shell_a, b = p->shell_b;
            float xa = SL[p->shell_slot[a]], xb = SL[p->shell_slot[b]];
            bxs[a] = xa + (xb - xa) * e; bys[a] = -sinf(u * PI) * 12;
            bxs[b] = xb + (xa - xb) * e;
            if (p->shell_u >= 1) {
                int tmp = p->shell_slot[a]; p->shell_slot[a] = p->shell_slot[b]; p->shell_slot[b] = tmp;
                p->sfx(SFX_CLICK); p->shell_a = -1;
                if (--p->shell_swaps <= 0) { p->step = 2; p->aux = t; }
            }
        }
        else if (p->step == 2) {                        // your turn
            p->clip = true; p->sink = 36;
            float wait = t - p->aux;
            if (wait > 5 && fmodf(wait, 3) < .7f) {     // a little help
                float tx = SL[p->shell_slot[p->shell_in]];
                float ph = fmodf(wait, 3) / .7f, rise = sinf(ph * PI);           // up, a wiggle, and back down
                front(p, ART_TAILTIP, (cx - p->x) / S + tx + 6 + sinf(c * 14) * 1.2f, -13 + 9 - rise * 9);
            }
            if (wait > 25) { p->shell_pick = p->shell_in; p->step = 3; p->aux = t; }
        }
        else if (p->step == 3) {                        // lift the box you picked
            float u = t - p->aux; int pk = p->shell_pick, in = p->shell_in; bool right = pk == in;
            float lift = clampf(u / .2f, 0, 1);
            bys[pk] = -40 * lift; if (u > .3f) show[pk] = false;
            if (!right) {                               // a sock, and he was somewhere else
                front(p, thing_art(LOOT_SOCK), (cx - p->x) / S + SL[p->shell_slot[pk]], 0);
                if (u > .7f) { float l2 = clampf((u - .7f) / .2f, 0, 1); bys[in] = -40 * l2; if (u > 1) show[in] = false; }
            }
            float pop = right ? u - .15f : u - .85f;
            if (pop > 0) {
                p->x = cx + SL[p->shell_slot[in]] * S; p->clip = pop < .3f; p->sink = 36 * (1 - clampf(pop / .25f, 0, 1));
                hop(q, clampf(pop / .45f, 0, 1));
                q->eyes = EYE_HAPPY; q->mouth = right ? MOUTH_SMILE : MOUTH_O;
                if (right) { hands(q, 9, -28, -9, -28); if (p->side == 0) { p->side = 1; p->sfx(SFX_TADA); for (int i = 0; i < 5; i++) emit(p, ART_STAR, rnd(p, -15, 17), rnd(p, -52, -38), rnd(p, -30, 30), rnd(p, -50, -10), 60, .7f); } }
                else { q->head.x = sinf(c * 16) * 1.5f; hands(q, 7, -12, -6, -12); q->hands_front = true; if (p->side == 0) { p->side = 1; p->sfx(SFX_COO); } }
            } else { p->clip = true; p->sink = 36; }
            if (u > 2.2f) { if (right) p->shell_round++; p->step = 4; p->aux = t; bubble(p, ART_SYM_WHAT, 4); }
        }
        else if (p->step == 4) {                        // again?
            float u = t - p->aux;
            q->lookx = 1; q->eyes = fmodf(u, 2) < 1.8f ? EYE_OPEN : EYE_BLINK; hands(q, 7, -9, -6, -8);
            for (int i = 0; i < 3; i++) show[i] = i != p->shell_pick && i != p->shell_in;
            if (p->shell_pick != p->shell_in) front(p, thing_art(LOOT_SOCK), (cx - p->x) / S + SL[p->shell_slot[p->shell_pick]], 0);
            if (u > 4.5f) { t = d = p->dur = p->t; break; }
        }
        if (p->step == 5) {                             // back to the middle for another go
            p->step = 0; p->t = 0; p->aux = 0; p->side = 1; p->shell_in = 1;
            for (int i = 0; i < 3; i++) p->shell_slot[i] = i;
            return;
        }
        for (int i = 0; i < 3; i++) if (show[i]) front(p, ART_CRATE, (cx - p->x) / S + bxs[i], bys[i]);
        if (p->step == 1 && p->shell_a >= 0) {          // the one hopping over goes on top
            Prop top = p->front[p->shell_a]; for (int i = p->shell_a; i < p->nfront - 1; i++) p->front[i] = p->front[i + 1]; p->front[p->nfront - 1] = top;
        }
        if (t < d) return;
        break;
    }
    case A_HOLES: {                                     // he pops up out of one of four holes; boop him before he ducks
        float cx = p->holes_cx, u = t - p->aux;
        const float UP = 17, DOWN = 56;                 // how far he has sunk: peeking, and gone
        p->dir = 1;
        #define AT(i) (cx + HOLES_X[i] * S)
        if (p->step == 0) {                             // he digs four holes, waves, and hops into one
            if (p->holes_w <= 0 && fabsf(p->x - cx) > 2 * S && t < 3) { p->dir = cx < p->x ? -1 : 1; stride(p, dt, 60, 12); if ((cx - p->x) * p->dir < 0) p->x = cx; p->aux = t; return; }
            float was = p->holes_w; p->holes_w = fminf(u, 1);
            for (int i = 0; i < 4; i++) if (was < i * .15f + .02f && p->holes_w >= i * .15f + .02f) {
                p->sfx(SFX_PLOP);
                for (int j = 0; j < 3; j++) emit(p, j ? ART_DIRT1 : ART_DIRT2, (AT(i) - p->x) / S + rnd(p, -6, 6), -3, rnd(p, -30, 30), rnd(p, -90, -50), 260, .5f);
            }
            if (u < .9f) { p->x = cx; q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE; hands(q, 10, -26 + sinf(c * 12) * 2, -8, -8); q->lookx = 1; return; }
            float k2 = clampf((u - .9f) / .35f, 0, 1), v = clampf((u - 1.25f) / .4f, 0, 1);
            p->x = cx + (AT(1) - cx) * k2; hop(q, k2 < 1 ? k2 : fminf(v * 2, 1));
            if (k2 >= 1) { p->clip = true; p->sink = v < .5f ? 0 : (v - .5f) * 2 * DOWN; q->eyes = EYE_SLY; }
            if (v >= 1) { p->step = 1; p->aux = t; p->holes_wait = .6f; p->sink = DOWN; p->side = 0; p->sfx(SFX_SWISH); }
            return;
        }
        p->clip = true; p->holes_w = 1;
        if (p->step == 1) {                             // under the ground, picking a hole
            p->sink = DOWN;
            if (p->holes_pops >= 12 || p->holes_stars >= 5) { p->step = 5; p->aux = t; p->side = 0; return; }
            if (u < p->holes_wait) return;
            int next = (p->holes_at + 1 + (int)rnd(p, 0, 3) % 3) % 4;
            p->holes_was_sock = p->holes_sock;
            p->holes_sock = p->holes_pops > 1 && !p->holes_was_sock && rnd(p, 0, 1) < .25f;
            p->holes_at = next; p->holes_hit = 0; p->holes_up = fmaxf(.55f, 1.3f - .13f * p->holes_stars);
            if (!p->holes_sock) p->x = AT(next);
            p->step = 2; p->aux = t; p->sfx(SFX_POP);
            return;
        }
        if (p->step == 2) {                             // up for a look around, then down again
            float up = clampf(u / .15f, 0, 1), down = clampf((u - .15f - p->holes_up) / .15f, 0, 1), lv = up * (1 - down);
            if (p->holes_sock) {                        // only a sock
                p->sink = DOWN;
                back(p, thing_art(LOOT_SOCK), (AT(p->holes_at) - p->x) / S, (1 - lv) * 14);
            } else {
                p->sink = DOWN - (DOWN - UP) * lv;
                hands(q, 8, -20, -8, -20); q->lookx = u < .15f + p->holes_up * .5f ? 1 : -1;
                if (u > p->holes_up - .2f) { q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE; q->lookx = 1; q->head.y = -1; }   // too slow: he laughs
            }
            if (down >= 1) { p->holes_pops++; p->step = 1; p->aux = t; p->holes_wait = rnd(p, .35f, 1.1f); }
            return;
        }
        if (p->step == 3) {                             // booped
            if (!p->side) { p->side = 1; p->holes_stars++; p->sfx(SFX_BOOP); emit(p, ART_STAR_PING, 9, -26 + UP, rnd(p, -10, 10), -30, 0, .5f); }
            hands(q, 8, -20, -8, -20); q->ears = EAR_FLAT;
            if (u < .3f) { p->sink = UP; q->eyes = EYE_SQUINT; q->mouth = MOUTH_O; q->head.x = -2; }
            else {                                      // a moment to see stars, then down he goes
                float v = clampf((u - .65f) / .35f, 0, 1); p->sink = UP + (DOWN - UP) * v * v; q->eyes = EYE_DIZZY; q->mouth = MOUTH_O;
                if (p->side == 1) { p->side = 2; for (int i = 0; i < 2; i++) emit(p, ART_STAR, i ? 11 : -10, -22 + UP, i ? 12 : -12, -20, 0, .6f); }
            }
            if (u > 1) { p->holes_pops++; p->step = 1; p->aux = t; p->side = 0; p->holes_wait = rnd(p, .4f, 1); }
            return;
        }
        if (p->step == 4) {                             // that was the sock: he pops up somewhere else, very pleased
            if (!p->side) {
                p->side = 1; if (p->holes_stars > 0) p->holes_stars--;
                int other = (p->holes_at + 1 + (int)rnd(p, 0, 3) % 3) % 4;
                p->x = AT(other); p->sfx(SFX_COO);
            }
            float sk = clampf(u / .12f, 0, 1);         // the sock drops back down
            if (sk < 1) back(p, thing_art(LOOT_SOCK), (AT(p->holes_at) - p->x) / S, sk * 14);
            float up = clampf((u - .15f) / .2f, 0, 1), down = clampf((u - 1.5f) / .2f, 0, 1), lv = up * (1 - down);
            p->sink = DOWN - (DOWN - UP - 1) * lv;
            hands(q, 8, -20, -8, -20); q->eyes = EYE_SLY; q->mouth = MOUTH_SMILE; q->lookx = 1;
            if (up >= 1 && p->side == 1) { p->side = 2; bubble(p, ART_SYM_BANG, 1); }
            if (down >= 1) { p->holes_pops++; p->step = 1; p->aux = t; p->side = 0; p->holes_wait = rnd(p, .4f, 1); }
            return;
        }
        bool won = p->holes_stars >= 5;
        if (p->step == 5) {                             // out he comes: all five, or another go?
            if (p->holes_sock) { p->holes_sock = false; p->x = AT(p->holes_at); }
            float v = clampf(u / .45f, 0, 1);
            p->sink = DOWN * (1 - v); p->clip = v < 1;
            if (v < 1) { hands(q, 9, -24, -9, -24); return; }
            float s = u - .45f;
            if (won) {
                if (!p->side) { p->side = 1; p->sfx(SFX_TADA); for (int i = 0; i < 6; i++) emit(p, ART_STAR, rnd(p, -22, 22), rnd(p, -56, -40), rnd(p, -40, 40), rnd(p, -60, -10), 60, .9f); }
                hop(q, fmodf(s * 2.2f, 1)); hands(q, 13, -29, -12, -29); q->eyes = EYE_HAPPY; q->mouth = MOUTH_SMILE;
                if (s > 2.2f) { p->step = 6; p->aux = t; }
            } else {
                if (!p->side) { p->side = 1; bubble(p, ART_SYM_WHAT, 4); }
                q->lookx = 1; q->eyes = fmodf(s, 2) < 1.8f ? EYE_OPEN : EYE_BLINK; hands(q, 7, -9, -6, -8);
                if (s > 4.5f) { p->step = 6; p->aux = t; p->bubble_t = 0; }
            }
            return;
        }
        if (p->step == 6) {                             // fills the holes back in, and that is that
            p->clip = false; p->sink = 0; p->holes_w = 1 - clampf(u / .7f, 0, 1);
            q->eyes = EYE_HAPPY; q->mouth = won ? MOUTH_SMILE : MOUTH_NONE;
            if (u < .7f) return;
            t = d = p->dur = p->t; break;
        }
        if (p->step == 7) {                             // you said yes: back down the hole for another go
            float v = clampf(u / .45f, 0, 1);
            hop(q, fminf(v * 2, 1)); p->sink = v < .5f ? 0 : (v - .5f) * 2 * DOWN; q->eyes = EYE_SLY;
            if (v >= 1) { p->holes_stars = 0; p->holes_pops = 0; p->holes_sock = false; p->step = 1; p->aux = t; p->holes_wait = .6f; p->side = 0; p->sfx(SFX_SWISH); }
            return;
        }
        #undef AT
        break;
    }
    default: break;
    }

    bool idle = p->act == A_IDLE || p->act == A_SIT || p->act == A_SLEEP || p->act == A_LAPTOP || p->act == A_CAMP;
    if (t < d && !(idle && t > .4f && snack_ledge(p, w))) return;
    if (p->act == A_DANCE && cursor_near(p, w, 220)) { pet_start(p, A_BOW); return; }
    if (p->act == A_HOLE_OUT || p->act == A_BOOP || p->act == A_EAT || p->act == A_PAWS || p->act == A_BOW || p->act == A_TAIL || p->act == A_YARN || p->act == A_SHELL || p->act == A_HOLES) { pet_start(p, A_IDLE); p->dur = rnd(p, .8f, 2); }
    else acts_choose(p, w);
}


// You clicked while the boxes are out: which one did you mean?
void acts_shell_click(Pet *p, const World *w) {
    static const float SL[3] = { -30, 0, 30 };
    if (p->step == 2) {
        float x = (w->cx - p->shell_cx) / p->S; int best = 0;
        for (int i = 1; i < 3; i++) if (fabsf(x - SL[p->shell_slot[i]]) < fabsf(x - SL[p->shell_slot[best]])) best = i;
        p->shell_pick = best; p->step = 3; p->aux = p->t; p->side = 0; p->sfx(SFX_CLICK);
    } else if (p->step == 4) { p->bubble_t = 0; p->step = 5; }
}

// Where the holes are, art pixels from the middle, and how open each one is.
const float HOLES_X[4] = { -51, -17, 17, 51 };
float holes_hole_w(const Pet *p, int i) { return 13 * clampf((p->holes_w - i * .15f) / .25f, 0, 1); }

// You clicked during the holes game: did you get him?
void acts_holes_click(Pet *p, const World *w) {
    float x = (w->cx - p->holes_cx) / p->S, h = (p->y - w->cy) / p->S;
    if (p->step == 5 && p->holes_stars < 5 && p->t - p->aux > .6f) { p->bubble_t = 0; p->step = 7; p->aux = p->t; p->side = 0; return; }
    if (p->step != 2 || h > 40 || h < -6) return;
    int best = 0;
    for (int i = 1; i < 4; i++) if (fabsf(x - HOLES_X[i]) < fabsf(x - HOLES_X[best])) best = i;
    if (best != p->holes_at || fabsf(x - HOLES_X[best]) > 17) return;
    float u = p->t - p->aux;
    if (u > .15f + p->holes_up + .08f) return;          // already gone
    p->step = p->holes_sock ? 4 : 3; p->aux = p->t; p->side = 0;
}

// The raccoon's mind and body. Knows nothing about Windows: it is handed a
// picture of the world and a time step, so the same inputs always replay.
#pragma once
#include "rig.h"

enum { CW = 240, CH = 172, OX = 120, OY = 112 };       // his canvas (wide enough for the holes game), and where his feet are in it

typedef struct { float x0, x1, y; intptr_t id; float wx; } Ledge; // id 0 is the floor of a monitor
typedef struct { float x0, y0, x1, y1; } Area;

typedef struct {
    Ledge ledge[96]; int ledges;
    Area mon[8]; int mons;
    float cx, cy;                                       // cursor
    int hour;                                           // 0-23
    bool (*window)(intptr_t id, Area *out);             // live rectangle, false once it is gone
} World;

typedef enum {
    // reflexes
    A_FALL, A_LAND, A_HELD, A_COYOTE, A_DIZZY, A_BOOP, A_PETTED, A_RIDE,
    // getting about
    A_IDLE, A_WALK, A_JUMP_PREP, A_CLIMB, A_BALLOON, A_UMBRELLA, A_HOLE_IN, A_AWAY, A_HOLE_OUT,
    // quiet
    A_SIT, A_SLEEP, A_SCRATCH, A_STRETCH, A_SNEEZE, A_LAPTOP, A_CAMP, A_FISH,
    // trouble
    A_SWEEP, A_KNOCK, A_PEEK, A_BOX, A_DANCE, A_RUMMAGE, A_SHOW, A_CHASE, A_POUNCE, A_PAWS, A_HEIST,
    // snacks
    A_PICK, A_WASH, A_EAT, A_GONE, A_TAIL, A_BOW,
    // rare
    A_TINY, A_PIGEON, A_UFO, A_REFUND, A_SUIT, A_TWIN,
    // winter
    A_SNOWLOOK, A_SNOWMAN, A_SKATE, A_SNOWBALL, A_SLED, A_COCOA,
    // hobbies
    A_KNIT, A_READ, A_PAINT, A_GUITAR, A_SCOPE,
    // games
    A_TEASE, A_YARN, A_SHELL, A_HOLES,
    ACTS
} Act;
#define ACTS_MAX 64

enum { SFX_BOOP, SFX_PURR, SFX_THUD, SFX_WHISTLE_DOWN, SFX_KNOCK, SFX_WHISTLE, SFX_POP, SFX_INFLATE, SFX_TADA,
       SFX_SPLASH, SFX_MUNCH, SFX_SAD, SFX_TUNE, SFX_SNEEZE, SFX_HOLE, SFX_ALERT, SFX_PLOP, SFX_UFO, SFX_COO,
       SFX_CLICK, SFX_SWISH, SFX_DIZZY, SFX_STRUM, SFXS };
enum { SFX_HUSH = 99 };                       // not a sound: stops whatever is playing

enum { SNACK_NONE, SNACK_BERRY, SNACK_DONUT, SNACK_COTTON };
enum { CALM, NORMAL, MENACE };

typedef struct { const char *art; float x, y, vx, vy, g, life; } Bit;      // particle, art pixels, world space
typedef struct { const char *art; float x, y; } Prop;                      // bottom centre, relative to feet
typedef struct { float x0, y0, x1, y1; u32 c; } Thread;

typedef struct Pet {
    // body, in screen pixels
    float x, y, vx, vy;
    int dir, S;                     // facing, scale
    intptr_t on; float onx, ony;    // ledge id he stands on, and where it was last tick
    Ledge at;

    Act act; float t, dur; int step;
    float tx; Act next; bool run, sneak, suit;  // walking towards tx, then next
    Ledge goal; float goalx;                   // travelling towards
    intptr_t skip; float skip_t;               // ledge to fall past
    float fall_from, spin, swing, shake, held_t;
    float aux; int prize, side, eating;        // scratch space for the scene in progress
    float phase, clock, blink, blink_next, ride;
    bool thrown;

    Pose pose; Tail tail;
    Prop back[4], front[5]; int nback, nfront;
    const char *hold; float holdx, holdy;      // item in the near hand
    Thread thread[3]; int nthread;
    Bit bit[24];
    const char *bubble; float bubble_t;
    bool clip; float sink;                     // hide what is below the ledge; how far he has sunk
    bool hole; float holew; bool beam; float hat_y;
    int hat_over;                              // temporary hat, -1 for none

    Look look;
    int mischief;
    int loot_now;                              // what he is carrying
    int snack; float snackx, snacky, snackvy; intptr_t snack_on; bool snack_rest, snack_seen;
    int cotton;                                // lessons learned about cotton candy
    int clicks; float click_t, pet_t, pet_travel, stare_t, stare_cool, chase_cool, heist_cool;
    float lcx, lcy;
    u32 rng;
    Act last; float loot_cool, cool[ACTS_MAX];
    u32 hats_owned, furn_owned;                // bit per hat, and per piece of furniture, he has found
    bool winter;                               // by the calendar
    bool snow, snowing; float snow_depth;      // winter and you want it; snow coming down now; how deep on the window tops
    float rare_t; u32 rare_seen; bool visitor; struct Pet *other;
    bool inbox, snatch, at_home, hidden, leaving;
    bool toy, toy_caught;                      // the yarn on your cursor is out; he got it
    float shell_cx; int shell_slot[3], shell_from[3], shell_in, shell_round, shell_swaps, shell_a, shell_b, shell_pick; float shell_u, shell_hint;
    float holes_cx, holes_w, holes_wait, holes_up; int holes_at, holes_stars, holes_pops, holes_hit; bool holes_sock, holes_was_sock;

    // hooks for the outside world
    void (*sfx)(int id);
    void (*got)(int loot);                     // he made off with something
    void (*got_hat)(int hat);
    void (*summon)(void);                      // the twin shows up
} Pet;

void pet_init(Pet *p, int scale, u32 seed);
void pet_enter(Pet *p, const World *w);                // comes out of a hole
void pet_tick(Pet *p, const World *w, float dt);
void pet_draw(const Pet *p, Canvas *c);                // clears and paints a CW x CH canvas
void pet_start(Pet *p, Act a);
void pet_press(Pet *p, const World *w);
void pet_release(Pet *p, const World *w, float vx, float vy, bool moved);
void pet_grab(Pet *p, const World *w);
void pet_snack(Pet *p, int kind, float x, float y);
void pet_toy(Pet *p, bool on);                         // the ball of yarn on your cursor
void pet_shell(Pet *p, const World *w);               // three boxes, guess which one he is in
void pet_holes(Pet *p, const World *w);               // he pops up out of four holes, you boop him
void pet_go_home(Pet *p);                              // dives down a hole and stays there
void pet_come_back(Pet *p, const World *w);
void pet_quit(Pet *p);                                 // the same, for good
bool pet_still(const Pet *p);                          // may be updated lazily
const char *snack_art(int kind);
int loot_pick(Pet *p);
const char *thing_art(int k);                          // loot index, THING_HAT + hat, or THING_FURN + furniture
bool winter_on(int month, int day);                    // Dec 21 to Mar 20

// shared between pet.c and acts.c
void acts_begin(Pet *p, const World *w);
void acts_tick(Pet *p, const World *w, float dt);
void acts_choose(Pet *p, const World *w);
float rnd(Pet *p, float a, float b);
void fall(Pet *p, float vx, float vy);
const Ledge *floor_at(const World *w, float x, float y);
Area monitor_at(const World *w, float x, float y);
void emit(Pet *p, const char *art, float x, float y, float vx, float vy, float g, float life);
void bubble(Pet *p, const char *symbol, float secs);
void drop_through(Pet *p, const World *w, float dt);
void acts_shell_click(Pet *p, const World *w);  // one tick of falling, umbrella or not
void acts_holes_click(Pet *p, const World *w);
float holes_hole_w(const Pet *p, int i);        // how open hole i is, in art pixels (half width)
extern const float HOLES_X[4];                  // where the holes are, art pixels from the middle
#define OFF ((intptr_t)-1)                              // standing on nothing
enum { LOOT_EMPTY = -1, LOOT_MISSED = -2 };              // loot_now when his paws are empty
enum { THING_HAT = LOOT, THING_FURN = LOOT + HATS };      // what he carries: loot, then hats, then furniture

#include "den.h"
#include "pet.h"
#include "save.h"
#include "words.h"
#include "plat.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { W = 400, H = 298 };
enum { K_NONE, K_HAT, K_NECK, K_LOOT, K_FUR, K_YARN, K_SIZE, K_SOUND, K_MISCHIEF, K_STARTUP, K_SEASONS, K_LANG, K_NAME, K_CLOSE, K_SLOT };
typedef struct { Box r; int kind, idx; } Spot;

// Rooms, in art pixels.
static const Box closet = { 16, 44, 142, 194 }, living = { 150, 52, 254, 194 }, stash = { 262, 44, 388, 194 };
static const Box shelf = { 16, 202, 388, 236 }, shop = { 16, 244, 388, 288 };
// where each piece of furniture stands in the living room: bottom centre, and the box you click
static const struct { int x, y; Box r; } slot_at[SLOTS] = {
    [SLOT_WALL_L] = { 176, 106, { 162, 84, 190, 108 } }, [SLOT_WALL_R] = { 231, 94, { 217, 72, 245, 96 } },
    [SLOT_FLOOR_L] = { 167, 188, { 154, 160, 181, 189 } }, [SLOT_FLOOR_R] = { 237, 188, { 223, 160, 251, 189 } },
    [SLOT_RUG] = { 202, 192, { 184, 186, 220, 194 } }, [SLOT_CEILING] = { 175, 66, { 158, 56, 246, 68 } },
    [SLOT_SHELF_L] = { 173, 140, { 158, 124, 188, 141 } }, [SLOT_SHELF_R] = { 229, 134, { 214, 118, 244, 135 } },
};

static bool open;
static Canvas scene, back;
static Spot spot[96]; static int nspot, hot = -1, focus = -1;
static Pet tenant; static World room;
static float open_in = -1, clock, changed_t;
static bool editing, dragging_win, dragging_pet, pressed;
static char edit[40]; static float caret;
static float mx = -1, my = -1, lmx, lmy;
static bool autostart, snowy;

// ---- palette ----
#define SOIL   0xFF8A5E4Bu
#define SOIL2  0xFF7A5143u
#define SOIL3  0xFF684439u
#define SOILHI 0xFF9C6D55u
#define GRASS  0xFF86AE6Eu
#define GRASS2 0xFF57835Cu
#define WOOD   0xFFAD7C52u
#define WOOD2  0xFF7F5643u
#define CREAM  0xFFFBF6EAu
#define PAPER  0xFFF6EBD3u
#define LABEL  0xFFF3DDB8u
static const u32 wall[3] = { 0xFFE9C7A9u, 0xFFEFD6AAu, 0xFFB9D0C1u };     // closet, living, stash

static u32 hash(int x, int y) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static bool in_box(Box b, float x, float y) { return x >= b.x0 && x < b.x1 && y >= b.y0 && y < b.y1; }

// The chunk of earth: a slab with a soft wobbly outline.
static bool earth(int x, int y) {
    if (y < 34) return false;
    float wob = sinf(y * .21f) * 1.5f + sinf(y * .07f + 1) * 2;
    float bot = H - 4 - (sinf(x * .09f) * 2 + sinf(x * .23f + 2) * 1.2f) - (x < 30 ? (30 - x) * (30 - x) / 60.f : 0) - (x > W - 30 ? (x - W + 30) * (x - W + 30) / 60.f : 0);
    return x >= 6 + wob && x < W - 6 - wob && y < bot;
}
static bool room_at(Box b, int x, int y) {               // rounded, like it was dug out
    float rx = (b.x1 - b.x0) / 2.f, ry = (b.y1 - b.y0) / 2.f, cx = b.x0 + rx, cy = b.y0 + ry;
    float dx = fabsf(x + .5f - cx) / rx, dy = fabsf(y + .5f - cy) / ry;
    return powf(dx, 6) + powf(dy, 6) <= 1;
}

static void paint_room(Canvas *c, Box b, u32 col, int floor_h) {
    for (int y = b.y0; y < b.y1; y++) for (int x = b.x0; x < b.x1; x++) {
        if (!room_at(b, x, y)) continue;
        bool edge = !room_at(b, x, y - 3) || !room_at(b, x - 2, y);
        u32 v = edge ? shade(col, -.18f) : col;
        if (y >= b.y1 - floor_h) v = ((x + (y - b.y1) * 7) / 9 % 5 == 0) ? WOOD2 : (y == b.y1 - floor_h ? shade(WOOD, .15f) : WOOD);
        else if (((x / 6 + y / 6) & 1) && !edge && (hash(x / 6, y / 6) & 3) == 0) v = shade(col, -.04f);   // faded wallpaper
        put(c, x, y, v);
    }
}
static void plank(Canvas *c, int x0, int x1, int y) { rect(c, x0, y, x1 - x0, 3, WOOD); rect(c, x0, y + 2, x1 - x0, 1, WOOD2); rect(c, x0 + 3, y + 3, 2, 3, WOOD2); rect(c, x1 - 5, y + 3, 2, 3, WOOD2); }
static void sign(Canvas *c, const char *s, int cx, int y) {
    int w = text_w(s) + 8;
    rect(c, cx - w / 2, y, w, 11, WOOD); rect(c, cx - w / 2, y + 10, w, 1, WOOD2);
    text(c, s, cx - w / 2 + 4, y + 2, LABEL);
}

static Pal pal;
static void stamp(Canvas *c, const char *art, int cx, int bottom) {      // with its ink outline
    static u32 px[48 * 40]; int w, h; sprite_size(art, &w, &h);
    Canvas t = { w + 2, h + 2, px };
    if (t.w > 48 || t.h > 40) return;
    clear(&t); sprite(&t, art, 1, 1, &pal, false); outline(&t, INK);
    blit(c, &t, cx - w / 2 - 1, bottom - h - 1);
}
static void furniture(Canvas *c, int f, int x, int y) {
    switch (f) {
    case F_PICTURE:                                     // a framed picture of the outside
        rect(c, x - 13, y - 20, 26, 20, WOOD2); rect(c, x - 11, y - 18, 22, 16, 0xFFBFD8DCu); rect(c, x - 11, y - 8, 22, 6, snowy ? CREAM : GRASS);
        ellipse(c, x + 5, y - 14, 3, 3, 0xFFF4CD66u); break;
    case F_LAMP: rect(c, x - 1, y - 94, 2, 94, WOOD2); ellipse(c, x, y - 96, 7, 5, 0xFFF4CD66u); rect(c, x - 7, y - 96, 15, 1, 0xFFD39F48u); break;
    case F_OLDRUG: ellipse(c, x, y - 3, 34, 3, 0xFFD9604Fu); ellipse(c, x, y - 3, 28, 2, 0xFFEB9A5Bu); break;
    case F_LIGHTS: stamp(c, ART_LIGHTS, x, y); stamp(c, ART_LIGHTS, x + 54, y); break;
    case F_RUG: stamp(c, ART_RUG, x, y); break;
    default: if (furn_art[f]) stamp(c, furn_art[f], x, y);
    }
}

static void build_back(void) {
    { Look look = save.look; rig_palette(&pal, &look); }
    Canvas *c = &back; clear(c);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        if (!earth(x, y)) continue;
        float band = y + sinf(x * .05f) * 4 + sinf(x * .13f) * 1.5f;
        u32 v = band < 70 ? SOIL : band < 150 ? SOIL2 : SOIL3;
        u32 h = hash(x, y);
        if ((h & 63) == 0) v = shade(v, .12f); else if ((h & 63) == 1) v = shade(v, -.12f);
        put(c, x, y, v);
    }
    // stones, roots and a long-forgotten bone
    for (int i = 0; i < 26; i++) {
        int x = 12 + (int)(hash(i, 7) % (W - 24)), y = 40 + (int)(hash(i, 9) % (H - 50)); float r = 1.2f + (hash(i, 3) % 3);
        if (earth(x, y + 3) && earth(x, y - 3)) { ellipse(c, x, y, r + 1, r, 0xFF9A8F8Au); ellipse(c, x - .5f, y - .5f, r, r - .6f, 0xFFB6AEA6u); }
    }
    for (int i = 0; i < 7; i++) {
        float x = 24 + i * 57 + (hash(i, 1) % 20), y = 36;
        for (int s = 0; s < 22 + (int)(hash(i, 2) % 18); s++) { put(c, (int)x, (int)y, 0xFF6E4A3Au); x += sinf(s * .5f + i) * .8f; y += 1; }
    }
    // rooms and passages
    for (int x = 142; x < 150; x++) rect(c, x, 172, 1, 14, SOIL3);
    for (int x = 254; x < 262; x++) rect(c, x, 172, 1, 14, SOIL3);
    rect(c, 196, 34, 12, 20, 0xFF4A3330u);                // the way in from the surface
    paint_room(c, closet, wall[0], 6); paint_room(c, living, wall[1], 6); paint_room(c, stash, wall[2], 6);
    for (int y = 40; y < 188; y += 6) { rect(c, 197, y, 10, 1, WOOD2); }   // ladder rungs
    rect(c, 196, 34, 1, 154, WOOD); rect(c, 207, 34, 1, 154, WOOD);
    paint_room(c, shelf, 0xFFDCC09Bu, 4); paint_room(c, shop, 0xFFD3B79Bu, 4);
    // closet shelves and the neckwear rail
    for (int i = 0; i < 4; i++) plank(c, closet.x0 + 6, closet.x1 - 6, 70 + i * 24);
    rect(c, closet.x0 + 8, 151, closet.x1 - closet.x0 - 16, 2, WOOD2); rect(c, closet.x0 + 8, 174, closet.x1 - closet.x0 - 16, 2, WOOD2);
    // stash shelves
    for (int i = 0; i < 5; i++) plank(c, stash.x0 + 5, stash.x1 - 5, 70 + i * 24);
    // living room: a baseboard and two little shelves, so the walls are never bare
    for (int y = 152; y < living.y1 - 9; y++) for (int x = living.x0; x < living.x1; x++)        // wooden panels on the lower wall
        if (room_at(living, x - 2, y) && room_at(living, x, y) && (x < 196 || x > 207)) put(c, x, y, y < 154 ? (y == 152 ? shade(WOOD, .15f) : WOOD) : (x - living.x0) % 9 == 0 ? shade(wall[1], -.16f) : shade(wall[1], (y & 1) ? -.07f : -.05f));
    for (int y = living.y1 - 9; y < living.y1 - 6; y++) for (int x = living.x0; x < living.x1; x++) if (room_at(living, x, y) && (x < 196 || x > 207)) put(c, x, y, y == living.y1 - 9 ? shade(WOOD, .1f) : WOOD2);
    plank(c, 160, 187, 140); plank(c, 215, 243, 134);
    // living room: whatever he has put up
    for (int i = 0; i < SLOTS; i++) if (save.decor[i] >= 0) furniture(c, save.decor[i], slot_at[i].x, slot_at[i].y);
    // grass on top, with a few tall blades
    for (int x = 0; x < W; x++) for (int y = 30; y < 40; y++) {
        if (!earth(x, y + 6)) continue;
        int top = 34 - (hash(x, 1) % 3 == 0) - (hash(x / 2, 5) % 5 == 0) * 2;
        if (y >= top && y < 38) put(c, x, y, snowy ? (y > 36 ? 0xFFDDE6EAu : CREAM) : y > 36 ? GRASS2 : GRASS);
    }
    ellipse(c, 202, 34, 11, 3, 0xFF2E2226u);              // front door
    // mushrooms and flowers
    static const struct { int x; u32 cap; } shroom[] = { { 150, 0xFFD9604Fu }, { 158, 0xFFEB9A5Bu }, { 300, 0xFFD9604Fu } };
    for (int i = 0; i < 3; i++) { rect(c, shroom[i].x, 29, 2, 5, CREAM); ellipse(c, shroom[i].x + 1, 28, 4, 2.5f, shroom[i].cap); put(c, shroom[i].x, 27, CREAM); }
    for (int i = 0; i < 5; i++) { int x = 236 + i * 9 + (int)(hash(i, 4) % 4); rect(c, x, 28, 1, 6, GRASS2); put(c, x, 27, i & 1 ? 0xFFF0B0A8u : 0xFFF4CD66u); put(c, x - 1, 27, CREAM); put(c, x + 1, 27, CREAM); put(c, x, 26, CREAM); }
    sign(c, tr(W_CLOSET), (closet.x0 + closet.x1) / 2, 46); sign(c, tr(W_STASH), (stash.x0 + stash.x1) / 2, 46);
}

// ---- items ----------------------------------------------------------------

static void tint(Canvas *t, u32 v) { for (int i = 0; i < t->w * t->h; i++) if (t->px[i]) t->px[i] = v; }
static void d_hat(Canvas *t, intptr_t a, int x, int y) { sprite_mid(t, hats[a].art, x, y, &pal, false); }
static void d_neck(Canvas *t, intptr_t a, int x, int y) { sprite_mid(t, necks[a].front, x, y, &pal, false); line(t, x, y - 9, x, y - 7, WOOD2); }
static void d_loot(Canvas *t, intptr_t a, int x, int y) { sprite_mid(t, loot_art[a], x, y, &pal, false); }
static void d_jar(Canvas *t, intptr_t a, int x, int y) {
    rect(t, x - 5, y - 13, 10, 13, 0xFFE8F1EEu);
    rect(t, x - 4, y - 9, 8, 9, fur_colour(a, 2)); rect(t, x - 4, y - 4, 8, 4, fur_colour(a, 1)); rect(t, x - 4, y - 9, 8, 1, fur_colour(a, 4));
    rect(t, x - 2, y - 7, 4, 2, fur_colour(a, 5));
    if (a != save.look.fur) { rect(t, x - 6, y - 15, 12, 3, WOOD); rect(t, x - 6, y - 13, 12, 1, WOOD2); }
    else { rect(t, x + 1, y - 22, 2, 12, WOOD); rect(t, x + 1, y - 13, 2, 3, fur_colour(a, 2)); }      // a brush in the open jar
}
static void d_yarn(Canvas *t, intptr_t a, int x, int y) {
    u32 c = accent_colour(a);
    ellipse(t, x, y - 5, 5, 5, c);
    for (int i = -3; i <= 3; i += 3) line(t, x - 4, y - 5 + i, x + 3, y - 8 + i, shade(c, -.25f));
    line(t, x + 4, y - 2, x + 7, y, c);
    if (a == save.look.accent) { line(t, x - 6, y - 12, x + 2, y - 4, 0xFFB1B7BAu); line(t, x + 6, y - 12, x - 1, y - 4, 0xFFB1B7BAu); }
}
static void d_doll(Canvas *t, intptr_t a, int x, int y) { sprite_mid(t, size_heads[a], x, y, &pal, false); }
static void d_sprite(Canvas *t, intptr_t a, int x, int y) { sprite_mid(t, (const char *)(intptr_t)a, x, y, &pal, false); }
static void d_chili(Canvas *t, intptr_t a, int x, int y) {        // the ones above how naughty he is are left pale
    Pal p = pal;
    if (a > save.mischief) { p.c['R'] = 0xFFC9B8A6u; p.c['r'] = 0xFFB3A291u; p.c['W'] = 0xFFDCCFC0u; p.c['G'] = 0xFFA89A8Cu; p.c['g'] = 0xFF948779u; }
    sprite_mid(t, chilis[a], x, y, &p, false);
}
static void d_pc(Canvas *t, intptr_t a, int x, int y) {          // an old computer; the screen goes dark if he waits to be opened
    (void)a; Pal p = pal;
    if (!autostart) p.c['G'] = p.c['K'];
    sprite_mid(t, ART_OLD_PC, x, y, &p, false);
}
static void d_lang(Canvas *t, intptr_t a, int x, int y) {      // a speech bubble that says which, as tall as the rest
    (void)a;
    const char *s = lang ? "ES" : "EN"; int w = text_w(s) + 6, x0 = x - w / 2;
    rect(t, x0, y - 12, w, 7, CREAM); rect(t, x0 + 1, y - 13, w - 2, 9, CREAM);
    rect(t, x - 3, y - 4, 3, 1, CREAM); rect(t, x - 3, y - 3, 2, 1, CREAM); put(t, x - 3, y - 2, CREAM);
    text(t, s, x0 + 3, y - 12, 0xFF4C729Au);
}

static void add_spot(int x0, int y0, int x1, int y1, int kind, int idx) { if (nspot < 96) spot[nspot++] = (Spot){ { x0, y0, x1, y1 }, kind, idx }; }
static void item(Canvas *c, void (*d)(Canvas *, intptr_t, int, int), intptr_t a, int x, int y, int kind, int idx, int w, int h, int gh) {
    add_spot(x - w / 2, y - h, x + w / 2, y + 1, kind, idx);
    bool lit = hot >= 0 && spot[hot].kind == kind && spot[hot].idx == idx;
    static u32 px[48 * 48]; Canvas t = { 48, 48, px };
    clear(&t); d(&t, a, 24, 40);
    if (gh == 1) tint(&t, mix(shade(c->px[(y - 4) * c->w + x], -.12f), INK, .1f));
    if (gh == 2) tint(&t, shade(c->px[(y - 4) * c->w + x], -.07f));
    if (!gh || lit) { outline(&t, lit ? CREAM : INK); if (lit) outline(&t, INK); }
    blit(c, &t, x - 24, y - 40 - (lit ? 1 : 0));
}

// ---- the room he lives in ---------------------------------------------------

static void tenant_noise(int id) { if (id != SFX_TUNE && id != SFX_HUSH) app_sound(id); }
static void nothing(int i) { (void)i; }
static void nobody(void) {}
static bool no_windows(intptr_t id, Area *o) { (void)id; (void)o; return false; }

static void tenant_reset(void) {
    pet_init(&tenant, 1, plat_ticks() | 1);
    tenant.sfx = tenant_noise; tenant.got = nothing; tenant.got_hat = nothing; tenant.summon = nobody;
    tenant.look = save.look; tenant.mischief = CALM; tenant.cotton = save.cotton;
    tenant.loot_cool = 1e9f; tenant.rare_t = 1e9f;
    room = (World){ 0 };
    room.mon[0] = (Area){ (float)living.x0 + 4, (float)living.y0, (float)living.x1 - 4, (float)living.y1 - 6 }; room.mons = 1;
    room.ledge[0] = (Ledge){ living.x0 + 6.f, living.x1 - 6.f, living.y1 - 6.f, 0, 0 }; room.ledges = 1;
    room.window = no_windows; room.hour = 12;
    tenant.x = 214; tenant.y = room.ledge[0].y; tenant.on = 0; tenant.at = room.ledge[0];
    pet_start(&tenant, A_AWAY); tenant.dur = 1.1f; tenant.hidden = true;
    for (int i = 0; i < ACTS; i++) tenant.cool[i] = 0;
    tenant.cool[A_CLIMB] = tenant.cool[A_CAMP] = tenant.cool[A_BALLOON] = 1e9f;
}

// ---- tooltip ----------------------------------------------------------------

static int wrap(const char *s, int width, char out[][96], int max) {
    int n = 0; char word[64]; char line_[96] = "";
    while (*s && n < max) {
        int l = 0; while (s[l] && s[l] != ' ' && s[l] != '\n' && l < 63) l++;
        memcpy(word, s, l); word[l] = 0;
        char trial[160]; snprintf(trial, sizeof trial, "%s%s%s", line_, *line_ ? " " : "", word);
        if (text_w(trial) > width && *line_) { snprintf(out[n++], 96, "%s", line_); snprintf(line_, sizeof line_, "%s", word); }
        else snprintf(line_, sizeof line_, "%s", trial);
        s += l;
        if (*s == '\n') { if (n < max) snprintf(out[n++], 96, "%s", line_); *line_ = 0; s++; }
        else if (*s == ' ') s++;
    }
    if (*line_ && n < max) snprintf(out[n++], 96, "%s", line_);
    return n;
}
static void tooltip(Canvas *c, const char *title, const char *body, int ax, int ay) {
    char lines[6][96]; int n = body && *body ? wrap(body, 130, lines, 6) : 0;
    int w = text_w(title);
    for (int i = 0; i < n; i++) if (text_w(lines[i]) > w) w = text_w(lines[i]);
    int h = 11 + n * 10 + 3; w += 10;
    int x = ax - w / 2, y = ay - h - 6;
    if (y < 2) y = ay + 22;
    if (x < 2) x = 2;
    if (x + w > W - 2) x = W - 2 - w;
    rect(c, x + 1, y + 1, w, h, shade(SOIL3, -.3f));        // shadow
    rect(c, x, y, w, h, PAPER); rect(c, x, y, w, 1, CREAM);
    rect(c, x - 1, y + 1, 1, h - 2, INK); rect(c, x + w, y + 1, 1, h - 2, INK); rect(c, x + 1, y - 1, w - 2, 1, INK); rect(c, x + 1, y + h, w - 2, 1, INK);
    put(c, x, y, INK); put(c, x + w - 1, y, INK); put(c, x, y + h - 1, INK); put(c, x + w - 1, y + h - 1, INK);
    text(c, title, x + 5, y + 3, 0xFF7F5643u);
    for (int i = 0; i < n; i++) text(c, lines[i], x + 5, y + 14 + i * 10, INK);
}
static void split(const char *s, char *title, char *body) {
    const char *nl = strchr(s, '\n');
    if (!nl) { snprintf(title, 64, "%s", s); *body = 0; return; }
    snprintf(title, 64, "%.*s", (int)(nl - s), s); snprintf(body, 160, "%s", nl + 1);
}

// ---- furniture --------------------------------------------------------------

// What clicking a spot in the living room puts there: the next piece he owns
// that fits and is not already up somewhere else, then nothing, then round again.
static int next_piece(int slot) {
    int now = save.decor[slot];
    for (int i = 1; i <= FURNS; i++) {
        int f = ((now < 0 ? -1 : now) + i) % (FURNS + 1);
        if (f == FURNS) return -1;
        if (!(save.furniture >> f & 1) || furn_kind[f] != slot_kind[slot]) continue;
        bool used = false;
        for (int j = 0; j < SLOTS; j++) if (j != slot && save.decor[j] == f) used = true;
        if (!used) return f;
    }
    return -1;
}

// ---- drawing a frame --------------------------------------------------------

static void label(Canvas *c, const char *s, int cx, int y, u32 col) { text(c, s, cx - text_w(s) / 2, y, col); }

static void compose(void) {
    Canvas *c = &scene;
    memcpy(c->px, back.px, (size_t)W * H * 4);
    nspot = 0;
    Look look = save.look; rig_palette(&pal, &look);

    // closet: the hats, then the neck things on the rail
    for (int i = 1; i < HATS; i++) {
        int col = (i - 1) % 5, row = (i - 1) / 5, x = closet.x0 + 15 + col * 24, y = 70 + row * 24;
        bool have = save.hats >> i & 1, worn = save.look.hat == i;
        item(c, d_hat, i, x, y, K_HAT, i, 22, 24, !have ? 1 : worn ? 2 : 0);
    }
    for (int i = 1; i < NECKS; i++) {
        int col = (i - 1) % 5, row = (i - 1) / 5, x = closet.x0 + 19 + col * 22;        // two rails, five on each
        item(c, d_neck, i, x, 162 + row * 23, K_NECK, i, 20, 20, save.look.neck == i ? 2 : 0);
    }
    // stash
    for (int i = 0; i < LOOT; i++) {
        int x = stash.x0 + 13 + (i % 6) * 20, y = 70 + (i / 6) * 24;
        item(c, d_loot, i, x, y, K_LOOT, i, 19, 22, save.loot[i] ? 0 : 1);
    }
    // paint and yarn
    label(c, tr(W_FUR), shelf.x0 + 30, 208, WOOD2);
    for (int i = 0; i < FURS; i++) item(c, d_jar, i, shelf.x0 + 70 + i * 18, 233, K_FUR, i, 16, 24, 0);
    label(c, tr(W_YARN), shelf.x0 + 228, 208, WOOD2);
    for (int i = 0; i < ACCENTS; i++) item(c, d_yarn, i, shelf.x0 + 262 + i * 13, 233, K_YARN, i, 13, 16, 0);
    // workshop: six little machines, each with its name and its state underneath
    u32 ink = 0xFF5C3F33u, dim = 0xFF8A6A55u;
    static const int col[6] = { 47, 109, 171, 233, 295, 357 };
    static const int head_x[4] = { -21, -10, 3, 18 };                                  // little to big, the bigger ones pale past the size he is
    for (int i = 0; i < 4; i++) item(c, d_doll, i, col[0] + head_x[i], 262, K_SIZE, i, 9 + i * 2, 13, i > save.size);
    item(c, d_sprite, (intptr_t)ART_BOOMBOX, col[1], 261, K_SOUND, 0, 20, 12, 0);
    if (save.volume) for (int i = 0; i < save.volume; i++) sprite(c, ART_NOTE2, col[1] + 12 + i * 6, 248 - (int)(sinf(clock * 4 + i) * 2), &pal, false);
    else sprite(c, ART_Z, col[1] + 12, 249, &pal, false);
    static const int chili_x[3] = { -9, 0, 10 };
    for (int i = 0; i < 3; i++) item(c, d_chili, i, col[2] + chili_x[i], 262, K_MISCHIEF, i, 9, 14, 0);
    item(c, d_pc, 0, col[3], 262, K_STARTUP, 0, 14, 14, 0);
    if (!autostart) sprite(c, ART_Z, col[3] + 10, 246, &pal, false);
    item(c, d_sprite, (intptr_t)ART_GLOBE_BIG, col[4], 262, K_SEASONS, 0, 14, 14, 0);
    if (!save.seasons) sprite(c, ART_Z, col[4] + 10, 246, &pal, false);
    else if (snowy) for (int i = 0; i < 3; i++) put(c, col[4] - 3 + i * 3, 251 + (int)(fmodf(clock * 6 + i * 2.3f, 7)), CREAM);
    item(c, d_lang, 0, col[5], 262, K_LANG, 0, 18, 14, 0);
    const char *names[6] = { tr(W_SIZE), tr(W_SOUND), tr(W_MISCHIEF), tr(W_STARTUP), tr(W_SEASONS), tr(W_LANGUAGE) };
    const char *vals[6] = { tr(W_SIZE_N + save.size), tr(W_SOUND_N + save.volume), tr(W_MISCHIEF_N + save.mischief), tr(W_STARTUP_N + !autostart),
                            tr(save.seasons ? W_ON : W_OFF), tr(W_LANG_NAME) };
    for (int i = 0; i < 6; i++) { label(c, names[i], col[i], 267, ink); label(c, vals[i], col[i], 277, dim); }

    // living room: what you can swap, and a fire if there is a fireplace
    for (int i = 0; i < SLOTS; i++) {
        Box r = slot_at[i].r;
        add_spot(r.x0, r.y0, r.x1, r.y1, K_SLOT, i);
        if (save.decor[i] == F_CANDLE && (int)(clock * 5 + sinf(clock * 3)) % 3 == 0) stamp(c, ART_FLAME, slot_at[i].x, slot_at[i].y - 6);
        if (save.decor[i] == F_HEARTH) { const char *fire = (int)(clock * 6) & 1 ? ART_FIRE1 : ART_FIRE2; stamp(c, fire, slot_at[i].x - 1, slot_at[i].y - 2); }
        if (hot >= 0 && spot[hot].kind == K_SLOT && spot[hot].idx == i)                 // a dotted frame around what you would change
            for (int x = r.x0; x < r.x1; x++) for (int y = r.y0; y < r.y1; y++)
                if ((x == r.x0 || x == r.x1 - 1 || y == r.y0 || y == r.y1 - 1) && ((x + y) & 1)) put(c, x, y, CREAM);
    }

    // the name on the sign out front, and the way out
    {
        const char *nm = editing ? edit : save.name;
        int w = text_w(nm) + 14; if (w < 40) w = 40;
        int x = 36, y = 10;
        rect(c, x + w / 2 - 1, y + 12, 3, 13, WOOD2);
        rect(c, x, y, w, 13, WOOD); rect(c, x, y + 12, w, 1, WOOD2);
        text(c, nm, x + 7, y + 3, LABEL);
        if (editing && fmodf(caret, 1) < .55f) rect(c, x + 7 + text_w(nm) + 1, y + 2, 1, 9, LABEL);
        add_spot(x, y, x + w, y + 26, K_NAME, 0);
        bool lit = hot >= 0 && spot[hot].kind == K_NAME;
        if (lit) { rect(c, x - 1, y - 1, w + 2, 1, CREAM); }
    }
    {
        const char *s = tr(W_BYE); int w = text_w(s) + 18, x = W - 36 - w, y = 12;
        bool lit = hot >= 0 && spot[hot].kind == K_CLOSE;
        rect(c, x + w / 2 - 1, y + 10, 3, 14, WOOD2);
        rect(c, x, y - lit, w, 12, lit ? shade(WOOD, .15f) : WOOD); rect(c, x, y + 11 - lit, w, 1, WOOD2);
        text(c, s, x + 5, y + 2 - lit, LABEL);
        line(c, x + w - 9, y + 3 - lit, x + w - 5, y + 7 - lit, LABEL); line(c, x + w - 5, y + 3 - lit, x + w - 9, y + 7 - lit, LABEL);
        add_spot(x, y, x + w, y + 24, K_CLOSE, 0);
    }

    // him
    {
        static u32 px[CW * CH]; Canvas t = { CW, CH, px };
        tenant.look = save.look;
        pet_draw(&tenant, &t);
        float ax = tenant.dir > 0 ? OX + .5f : CW - OX - .5f;
        int ox = (int)lroundf(tenant.x - ax), oy = (int)lroundf(tenant.y - OY);
        for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) {
            u32 v = t.px[y * CW + x]; int sx = ox + x, sy = oy + y;
            if (v && sx >= living.x0 - 30 && sx < living.x1 + 30 && sy >= 0 && sy < living.y1) put(c, sx, sy, v);
        }
    }

    // what is under the pointer
    int show = hot >= 0 ? hot : focus;
    char title[64], body[160], tmp[200];
    if (editing) tooltip(c, tr(W_RENAME), 0, 70, 40);
    else if (show >= 0) {
        Spot *s = &spot[show]; int ax = (s->r.x0 + s->r.x1) / 2, ay = s->r.y0;
        switch (s->kind) {
        case K_HAT:
            if (!(save.hats >> s->idx & 1)) tooltip(c, "?", tr(W_NOT_FOUND), ax, ay);
            else { split(tr(W_HAT_N + s->idx), title, body); if (save.look.hat == s->idx) { snprintf(tmp, sizeof tmp, "%s %s", body, tr(W_TAKE_OFF)); tooltip(c, title, tmp, ax, ay); } else tooltip(c, title, body, ax, ay); }
            break;
        case K_NECK: split(tr(W_NECK_N + s->idx), title, body); if (save.look.neck == s->idx) { snprintf(tmp, sizeof tmp, "%s %s", body, tr(W_TAKE_OFF)); tooltip(c, title, tmp, ax, ay); } else tooltip(c, title, body, ax, ay); break;
        case K_LOOT:
            if (!save.loot[s->idx]) tooltip(c, "?", tr(W_EMPTY), ax, ay);
            else { split(tr(W_LOOT_N + s->idx), title, body); if (save.loot[s->idx] > 1) { char times[48]; snprintf(times, sizeof times, tr(W_TIMES), save.loot[s->idx]); snprintf(tmp, sizeof tmp, "%s %s", body, times); tooltip(c, title, tmp, ax, ay); } else tooltip(c, title, body, ax, ay); }
            break;
        case K_FUR: tooltip(c, tr(W_FUR_N + s->idx), 0, ax, ay); break;
        case K_YARN: tooltip(c, tr(W_YARN_N + s->idx), 0, ax, ay); break;
        case K_SIZE: tooltip(c, tr(W_SIZE_N + s->idx), 0, ax, ay); break;
        case K_MISCHIEF: tooltip(c, tr(W_MISCHIEF_N + s->idx), 0, ax, ay); break;
        case K_SOUND: tooltip(c, tr(W_SOUND), tr(W_SOUND_N + save.volume), ax, ay); break;
        case K_STARTUP: tooltip(c, tr(W_STARTUP), tr(W_STARTUP_TIP), ax, ay); break;
        case K_SEASONS: tooltip(c, tr(W_SEASONS), tr(W_SEASONS_TIP), ax, ay); break;
        case K_SLOT: {
            int f = save.decor[s->idx];
            if (f >= 0) { split(tr(W_FURN_N + f), title, body); snprintf(tmp, sizeof tmp, "%s %s", body, tr(W_DECOR_TIP)); tooltip(c, title, tmp, ax, ay); }
            else tooltip(c, tr(W_SLOT_N + s->idx), tr(next_piece(s->idx) >= 0 ? W_DECOR_EMPTY : W_DECOR_NONE), ax, ay);
            break;
        }
        case K_LANG: tooltip(c, tr(W_LANGUAGE), tr(W_LANG_NAME), ax, ay); break;
        case K_NAME: tooltip(c, save.name, tr(W_NAME_HINT), ax, s->r.y1 + 30); break;
        case K_CLOSE: break;
        }
    }
}

static void present(void) { den_plat_present(scene.px, W, H); }

// ---- doing things -----------------------------------------------------------

static void react(void) { tenant.look = save.look; if (!tenant.hidden && tenant.on != OFF && tenant.act != A_HELD) pet_start(&tenant, A_BOW); changed_t = .5f; }
void den_close(void) {
    if (!open) return;
    if (editing) { editing = false; if (*edit) snprintf(save.name, sizeof save.name, "%s", edit); app_settings_changed(); }
    open = dragging_win = dragging_pet = pressed = false;
    den_plat_close();
    save_write(); app_den_closed();
}
static void activate(Spot *s) {
    app_sound(SFX_CLICK);
    switch (s->kind) {
    case K_HAT: if (save.hats >> s->idx & 1) { save.look.hat = save.look.hat == s->idx ? HAT_NONE : s->idx; react(); } else { tenant.bubble = ART_SYM_WHAT; tenant.bubble_t = 1; } break;
    case K_NECK: save.look.neck = save.look.neck == s->idx ? NECK_NONE : s->idx; react(); break;
    case K_LOOT: if (save.loot[s->idx]) { tenant.bubble = ART_SYM_HEART; tenant.bubble_t = 1.2f; } break;
    case K_FUR: save.look.fur = s->idx; react(); break;
    case K_YARN: save.look.accent = s->idx; react(); break;
    case K_SIZE: save.size = s->idx; break;
    case K_SOUND: save.volume = (save.volume + 1) % 3; if (save.volume) app_sound(SFX_BOOP); break;
    case K_MISCHIEF: save.mischief = s->idx; if (s->idx == MENACE) { tenant.bubble = ART_SYM_BANG; tenant.bubble_t = 1; } break;
    case K_STARTUP: autostart = !autostart; autostart_set(autostart); autostart = autostart_get(); break;
    case K_SEASONS: save.seasons = !save.seasons; build_back(); break;
    case K_SLOT: {
        int f = next_piece(s->idx);
        if (f < 0 && save.decor[s->idx] < 0) { tenant.bubble = ART_SYM_WHAT; tenant.bubble_t = 1; break; }
        save.decor[s->idx] = (int8_t)f; build_back(); react(); break;
    }
    case K_LANG: save.lang = lang = !lang; build_back(); break;
    case K_NAME: editing = true; snprintf(edit, sizeof edit, "%s", save.name); caret = 0; break;
    case K_CLOSE: den_close(); return;
    }
    app_settings_changed();
}
static int spot_at(float x, float y) {
    for (int i = nspot - 1; i >= 0; i--) if (in_box(spot[i].r, x, y)) return i;
    return -1;
}
static bool on_tenant(float x, float y) {
    return !tenant.hidden && fabsf(x - tenant.x) < 12 && y > tenant.y - 34 && y < tenant.y + 2;
}

static void type_char(unsigned ch) {
    if (ch == '\r') { editing = false; if (*edit) snprintf(save.name, sizeof save.name, "%s", edit); app_settings_changed(); return; }
    if (ch == 27) { editing = false; return; }
    size_t n = strlen(edit);
    if (ch == 8) { while (n && (edit[n - 1] & 0xC0) == 0x80) edit[--n] = 0; if (n) edit[--n] = 0; return; }
    if (ch < 32 || text_w(edit) > 100) return;
    char u[4]; int l = ch < 0x80 ? 1 : ch < 0x800 ? 2 : 3;
    if (l == 1) u[0] = (char)ch;
    else if (l == 2) { u[0] = (char)(0xC0 | ch >> 6); u[1] = (char)(0x80 | (ch & 63)); }
    else { u[0] = (char)(0xE0 | ch >> 12); u[1] = (char)(0x80 | (ch >> 6 & 63)); u[2] = (char)(0x80 | (ch & 63)); }
    if (n + l < sizeof edit) { memcpy(edit + n, u, l); edit[n + l] = 0; }
}

void den_mouse_move(float x, float y) {
    mx = x; my = y;
    if (!dragging_win && pressed && !dragging_pet && on_tenant(lmx, lmy) && (fabsf(x - lmx) > 2 || fabsf(y - lmy) > 2)) {
        room.cx = x; room.cy = y; pet_grab(&tenant, &room); dragging_pet = tenant.act == A_HELD;
    }
    int was = hot; hot = dragging_pet ? -1 : spot_at(x, y);
    if (hot != was && hot >= 0) focus = -1;
}
void den_mouse_leave(void) { mx = my = -1; hot = -1; }
void den_mouse_down(float x, float y) {
    pressed = true; lmx = x; lmy = y;
    if (editing && (hot < 0 || spot[hot].kind != K_NAME)) type_char('\r');
    if (spot_at(x, y) < 0 && !on_tenant(x, y)) dragging_win = true;
}
void den_mouse_up(float x, float y) {
    bool was_pressed = pressed; pressed = false;
    if (dragging_win) { dragging_win = false; return; }
    if (dragging_pet) { dragging_pet = false; pet_release(&tenant, &room, 0, 0, true); return; }
    if (!was_pressed) return;
    int s = spot_at(x, y);
    if (s >= 0 && spot[s].kind == K_SLOT && on_tenant(x, y)) s = -1;
    if (s >= 0 && s == spot_at(lmx, lmy)) activate(&spot[s]);
    else if (on_tenant(x, y)) { room.cx = x; room.cy = y; pet_press(&tenant, &room); if (tenant.act == A_BOOP) app_sound(SFX_BOOP); }
}
void den_char(unsigned ch) { if (editing) type_char(ch); }
void den_key(int key, bool shift) {
    if (editing) return;
    if (key == KEY_ESC) { den_close(); return; }
    if (key == KEY_TAB || key == KEY_RIGHT || key == KEY_DOWN || key == KEY_LEFT || key == KEY_UP) {
        int d = (key == KEY_LEFT || key == KEY_UP || (key == KEY_TAB && shift)) ? -1 : 1;
        focus = (focus < 0 ? (d > 0 ? -1 : 0) : focus) + d; if (focus < 0) focus = nspot - 1; if (focus >= nspot) focus = 0;
        hot = -1; return;
    }
    if ((key == KEY_ENTER || key == KEY_SPACE) && focus >= 0 && focus < nspot) activate(&spot[focus]);
}
bool den_dragging_window(void) { return dragging_win; }
bool den_hand_cursor(void) { return hot >= 0 || on_tenant(mx, my); }

// ---- public -------------------------------------------------------------------

void den_init(void) { scene = canvas_new(W, H); back = canvas_new(W, H); }
void den_snow(bool on) { if (on != snowy) { snowy = on; if (open) build_back(); } }
bool den_is_open(void) { return open; }
void den_open_later(float secs) { open_in = secs; }

void den_open(void) {
    open_in = -1;
    if (open) { den_plat_raise(); return; }
    autostart = autostart_get();
    build_back(); tenant_reset();
    den_plat_open(W, H, save.name); open = true;
    hot = focus = -1; editing = false; pressed = dragging_win = dragging_pet = false; mx = my = -1;
    compose(); present();
    den_plat_show();
    app_sound(SFX_HOLE);
    app_den_opened();
}

void den_tick(float dt) {
    if (open_in > 0 && (open_in -= dt) <= 0) den_open();
    if (!open) return;
    clock += dt; caret += dt; if (changed_t > 0) changed_t -= dt;
    if (dragging_pet) den_plat_cursor(&room.cx, &room.cy);
    else { room.cx = mx < 0 ? -999 : mx; room.cy = my < 0 ? -999 : my; }
    pet_tick(&tenant, &room, dt);
    if (!tenant.hidden && tenant.act == A_AWAY) tenant.hidden = true;
    if (tenant.leaving || (tenant.act == A_AWAY && tenant.t > 1.2f && tenant.hidden)) { tenant.leaving = false; pet_enter(&tenant, &room); }
    compose(); present();
}

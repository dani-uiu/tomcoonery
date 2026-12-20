// The right-click menu. Instead of a grey system menu, he holds up a paper
// card: his little face peeks over the top, paws on the edge, snacks laid
// out on a picnic cloth.
#include "menu.h"
#include "pet.h"
#include "words.h"
#include "plat.h"
#include <math.h>

#define PAPER  0xFFF6EBD3u
#define CREAM  0xFFFBF6EAu
#define LIP    0xFFE0CBA8u
#define HILITE 0xFFF0D9AEu
#define BROWN  0xFF5C3F33u
#define DIM    0xFF9C806Au
#define BYE    0xFFB0574Au
#define SOIL   0xFF8A5E4Bu
#define GRASS  0xFF86AE6Eu
#define WOOD2  0xFF7F5643u

enum { PAD = 5, ICON = 12, ROW = 13, CLOTH = 17, TOYS = 17, MAXW = 220, MAXH = 220, SHOW = 21 };
typedef struct { int id; Box r; } Spot;

static Canvas cv; static int W, H, ox, oy;
static MenuInfo info; static Pal pal;
static Spot spot[12]; static int nspot, hot = -1;
static float age, knob, blink_t = 3;
static bool key_nav;
static u32 pup_px[CW * CH]; static Canvas pup = { CW, CH, pup_px };
static int TOP = 30, line_y;               // line_y: puppet row that sits on the card edge

static bool in(Box b, int x, int y) { return x >= b.x0 && x < b.x1 && y >= b.y0 && y < b.y1; }
static float ease(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return 1 - (1 - t) * (1 - t); }
static const char *label_of(int id) {
    switch (id) {
    case MENU_OPEN: return tr(W_OPEN);
    case MENU_HOME: return tr(info.at_home ? W_BACK : W_HOME);
    case MENU_SOUND: return tr(W_SOUND_ON);
    case MENU_QUIT: return tr(W_QUIT);
    }
    return "";
}

// ---- icons, drawn small and outlined like everything else ------------------

static u32 icon_px[16 * 16];
static Canvas icon_begin(void) { Canvas t = { 16, 16, icon_px }; clear(&t); return t; }
static void icon_end(Canvas *t, int x, int y) { outline(t, INK); blit(&cv, t, x - 2, y - 2); }

static void icon_burrow(int x, int y, bool lift) {
    Canvas t = icon_begin(); int b = 12 - lift;
    for (int j = 0; j < 7; j++) for (int i = 0; i < 12; i++) {
        float dx = (i - 5.5f) / 6, dy = (j - 6.5f) / 7;
        if (dx * dx + dy * dy <= 1) put(&t, 2 + i, b - 7 + j, j < 2 ? GRASS : SOIL);
    }
    ellipse(&t, 7.5f, b - 1.5f, 1.6f, 2.2f, 0xFF2E2226u);
    rect(&t, 11, b - 11, 1, 5, WOOD2); rect(&t, 12, b - 11, 3, 2, 0xFFD9604Fu);         // a flag, so it reads as home
    icon_end(&t, x, y);
}
static void icon_hole(int x, int y, bool lift, bool back) {
    Canvas t = icon_begin();
    ellipse(&t, 7.5f, 10.5f, 6.5f, 2.2f, SOIL);
    u32 tmp[10 * 12]; Canvas f = { 10, 12, tmp }; clear(&f);
    sprite(&f, ART_TINY, 0, 0, &pal, false);
    int show = back ? 8 + lift : 5 - lift * 2;                                        // coming up, or going down
    for (int j = 0; j < show; j++) for (int i = 0; i < 10; i++) if (tmp[j * 10 + i]) put(&t, 3 + i, 10 - show + j, tmp[j * 10 + i]);
    ellipse(&t, 7.5f, 11, 5, 1.2f, 0xFF2E2226u);
    if (!back) { put(&t, 2, 6 + lift, CREAM); put(&t, 13, 5 + lift, CREAM); put(&t, 1, 8, CREAM); }   // a little dust
    icon_end(&t, x, y);
}
static void icon_note(int x, int y, bool lift, bool on) {
    Canvas t = icon_begin();
    silhouette(&t, ART_NOTE1, 4, 5 - lift, on ? 0xFF6E9BC9u : DIM);
    if (on && lift) { put(&t, 11, 5, 0xFF6E9BC9u); put(&t, 12, 4, 0xFF6E9BC9u); }
    icon_end(&t, x, y);
}
static void icon_paw(int x, int y, bool lift) {
    Canvas t = icon_begin();
    float wob = lift ? sinf(age * 14) * 1.2f : 0;                                 // waving
    u32 c = fur_colour(info.look.fur, 1), pad = 0xFFF2A7A0u;
    ellipse(&t, 7.5f + wob, 9.5f, 3.4f, 2.8f, c);
    static const float tx[4] = { 3.6f, 6.2f, 8.8f, 11.4f }, ty[4] = { 6.4f, 4.6f, 4.6f, 6.4f };
    for (int i = 0; i < 4; i++) ellipse(&t, tx[i] + wob * (1 + (ty[i] < 5) * .3f), ty[i], 1.25f, 1.35f, c);
    ellipse(&t, 7.5f + wob, 10, 1.8f, 1.2f, pad);
    for (int i = 0; i < 4; i++) put(&t, (int)(tx[i] + wob), (int)ty[i], pad);
    icon_end(&t, x, y);
}

// ---- the card ----------------------------------------------------------------

static int width_needed(void) {
    int w = 0, ids[] = { MENU_OPEN, MENU_HOME, MENU_SOUND, MENU_QUIT };
    for (int i = 0; i < 4; i++) {
        int need = PAD + ICON + 4 + text_w(label_of(ids[i])) + (ids[i] == MENU_SOUND ? 20 : 0) + PAD + 2;
        if (need > w) w = need;
    }
    int snack = PAD + ICON + 4 + text_w(tr(W_COTTON)) + PAD + 2;
    if (snack > w) w = snack;
    for (int i = W_PLAY_YARN; i <= W_PLAY_HOLES; i++) {
        int play = PAD + ICON + 4 + text_w(tr(i)) + PAD + 2;
        if (play > w) w = play;
    }
    return w < 104 ? 104 : w > MAXW - 4 ? MAXW - 4 : w;
}

static void row_hilite(int y, int h) {
    rect(&cv, 3, y, W - 6, h, HILITE);
    put(&cv, 3, y, PAPER); put(&cv, W - 4, y, PAPER); put(&cv, 3, y + h - 1, PAPER); put(&cv, W - 4, y + h - 1, PAPER);
}
static void add(int id, int x0, int y0, int x1, int y1) { if (nspot < 12) spot[nspot++] = (Spot){ id, { x0, y0, x1, y1 } }; }
static bool is_hot(int id) { return hot >= 0 && spot[hot].id == id; }

static void compose(void) {
    clear(&cv); nspot = 0;
    int cw = W - 2, y0 = TOP + (int)lroundf((1 - ease(age / .14f)) * -3);     // the card settles in
    int h = H - 3 - TOP;

    // he stands behind the card, so it hides everything below his eyes
    float peek = ease((age - .08f) / .28f);
    {
        Pose q = pose_stand(); Tail tail = { 0 };
        q.lookx = hot >= 0 ? -1 : 0; q.looky = hot >= 0 ? 1 : 0;
        if (blink_t < .12f) q.eyes = EYE_BLINK; else if (hot >= 0 && spot[hot].id == MENU_QUIT) q.eyes = EYE_SAD;
        else if (hot >= 0 && ((spot[hot].id >= MENU_BERRY && spot[hot].id <= MENU_COTTON) || spot[hot].id >= MENU_YARN)) { q.eyes = EYE_HAPPY; q.mouth = MOUTH_SMILE; }
        clear(&pup); rig_draw(&pup, &q, &tail, &info.look, OX, OY); outline(&pup, INK);
        int dy = y0 - line_y + (int)lroundf((1 - peek) * (SHOW + 4)), dx = cw - 22 - OX;
        for (int j = 0; j < line_y + 2 && j < CH; j++) for (int i = 0; i < CW; i++) { u32 v = pup_px[j * CW + i]; if (v) put(&cv, i + dx, j + dy, v); }
    }
    int hx = cw - 22;

    // the card: soft shadow, paper, a thicker bottom edge, an ink line round it
    for (int y = y0 + 2; y < y0 + h + 2; y++) for (int x = 2; x < cw + 2; x++) if (!get(&cv, x, y)) put(&cv, x, y, 0x46000000u);
    rect(&cv, 0, y0, cw, h, INK);
    rect(&cv, 1, y0 + 1, cw - 2, h - 2, PAPER);
    rect(&cv, 1, y0 + h - 3, cw - 2, 2, LIP);
    rect(&cv, 2, y0 + 1, cw - 4, 1, CREAM);
    put(&cv, 0, y0, 0); put(&cv, cw - 1, y0, 0); put(&cv, 0, y0 + h - 1, 0); put(&cv, cw - 1, y0 + h - 1, 0);
    put(&cv, 1, y0 + 1, INK); put(&cv, cw - 2, y0 + 1, INK); put(&cv, 1, y0 + h - 2, INK); put(&cv, cw - 2, y0 + h - 2, INK);

    // paws holding the edge
    if (peek > .6f) {
        Canvas t = icon_begin();
        u32 c = fur_colour(info.look.fur, 1);
        rect(&t, 1, 6, 4, 3, c); rect(&t, 12, 6, 4, 3, c);
        outline(&t, INK); blit(&cv, &t, hx - 8, y0 - 7);
    }

    int y = y0 + 4, tx = PAD + ICON + 4;
    // visit the burrow
    if (is_hot(MENU_OPEN)) row_hilite(y, ROW);
    icon_burrow(PAD, y, is_hot(MENU_OPEN));
    text(&cv, tr(W_OPEN), tx, y + 2, BROWN);
    add(MENU_OPEN, 1, y, cw - 1, y + ROW); y += ROW + 1;

    // snacks on a picnic cloth
    int hot_snack = hot >= 0 && spot[hot].id >= MENU_BERRY && spot[hot].id <= MENU_COTTON ? spot[hot].id : 0;
    const char *sl = hot_snack ? tr(W_BERRY + hot_snack - MENU_BERRY) : tr(W_SNACK);
    text(&cv, sl, tx, y + 1, hot_snack ? BROWN : DIM);
    y += 11;
    int cx0 = 4, cx1 = cw - 4;
    for (int j = 0; j < CLOTH - 4; j++) for (int i = cx0; i < cx1; i++) {
        bool a = ((i - cx0) / 3) & 1, b = (j / 3) & 1;
        put(&cv, i, y + 2 + j, a && b ? 0xFFE07A6Eu : a || b ? 0xFFF0B3A5u : CREAM);
    }
    for (int i = cx0 + 1; i < cx1 - 1; i += 2) { put(&cv, i, y + 2 + CLOTH - 4, 0xFFE07A6Eu); }   // fringe
    static const int kinds[3] = { SNACK_BERRY, SNACK_DONUT, SNACK_COTTON };
    int slot = (cx1 - cx0) / 3;
    for (int i = 0; i < 3; i++) {
        int sx = cx0 + slot * i + slot / 2, id = MENU_BERRY + i;
        bool lit = is_hot(id) && info.can_snack;
        if (info.can_snack) add(id, cx0 + slot * i, y, cx0 + slot * (i + 1), y + CLOTH);
        u32 tmp[24 * 20]; Canvas t = { 24, 20, tmp }; clear(&t);
        sprite_mid(&t, snack_art(kinds[i]), 12, 16, &pal, false);
        if (!info.can_snack) for (int p = 0; p < 24 * 20; p++) if (tmp[p]) tmp[p] = mix(tmp[p], PAPER, .6f);
        outline(&t, info.can_snack ? INK : DIM);
        int lift = lit ? 2 + (int)lroundf(sinf(age * 9) * .7f) : 0;
        if (lit) for (int q = -3; q <= 3; q++) put(&cv, sx + q, y + 13, 0xFFC9675Du);    // shadow on the cloth
        blit(&cv, &t, sx - 12, y - 2 - lift);
    }
    y += CLOTH + 1;

    // games, on a little wooden board
    int hot_toy = hot >= 0 && spot[hot].id >= MENU_YARN && spot[hot].id <= MENU_HOLES ? spot[hot].id : 0;
    text(&cv, hot_toy ? tr(W_PLAY_YARN + hot_toy - MENU_YARN) : tr(W_PLAY), tx, y + 1, hot_toy ? BROWN : DIM);
    y += 11;
    for (int i = cx0; i < cx1; i++) { put(&cv, i, y + TOYS - 4, WOOD2); put(&cv, i, y + TOYS - 3, shade(WOOD2, -.2f)); }
    int third = (cx1 - cx0) / 3;
    for (int i = 0; i < 3; i++) {
        int id = MENU_YARN + i, sx = cx0 + third * i + third / 2;
        bool can = info.can_play, lit = is_hot(id) && can;
        if (can) add(id, cx0 + third * i, y, cx0 + third * (i + 1), y + TOYS);
        u32 tmp[24 * 20]; Canvas t = { 24, 20, tmp }; clear(&t);
        if (i == 0) {                                   // yarn on a string
            line(&t, 15, 5, 12, 9, pal.c['A']);
            sprite_mid(&t, ART_YARN, 12, 16, &pal, false);
        } else if (i == 1) sprite_mid(&t, ART_CRATE_S, 12, 16, &pal, false);
        else sprite_mid(&t, ART_HOLES_S, 12, 17, &pal, false);   // peekaboo holes
        if (!can) for (int p = 0; p < 24 * 20; p++) if (tmp[p]) tmp[p] = mix(tmp[p], PAPER, .6f);
        outline(&t, can ? INK : DIM);
        int lift = lit ? 2 + (int)lroundf(sinf(age * 9) * .7f) : 0;
        blit(&cv, &t, sx - 12, y - 4 - lift);
    }
    y += TOYS + 1;

    // home / back
    if (is_hot(MENU_HOME)) row_hilite(y, ROW);
    icon_hole(PAD, y, is_hot(MENU_HOME), info.at_home);
    text(&cv, label_of(MENU_HOME), tx, y + 2, BROWN);
    add(MENU_HOME, 1, y, cw - 1, y + ROW); y += ROW;

    // sound, with a switch
    if (is_hot(MENU_SOUND)) row_hilite(y, ROW);
    icon_note(PAD, y, is_hot(MENU_SOUND), info.sound);
    text(&cv, tr(W_SOUND_ON), tx, y + 2, BROWN);
    {
        int sx = cw - PAD - 15, sy = y + 3;
        u32 track = info.sound ? GRASS : 0xFFCDB89Du;
        rect(&cv, sx + 1, sy, 13, 7, INK); rect(&cv, sx, sy + 1, 15, 5, INK);
        rect(&cv, sx + 1, sy + 1, 13, 5, track); rect(&cv, sx + 2, sy + 1, 11, 1, shade(track, -.15f));
        int kx = sx + 1 + (int)lroundf(knob * 8);
        rect(&cv, kx, sy, 5, 7, INK); rect(&cv, kx + 1, sy + 1, 3, 5, CREAM); put(&cv, kx + 1, sy + 5, LIP); put(&cv, kx + 3, sy + 5, LIP);
    }
    add(MENU_SOUND, 1, y, cw - 1, y + ROW); y += ROW;

    // stitches
    for (int x = 6; x < cw - 6; x += 3) { put(&cv, x, y + 2, LIP); put(&cv, x + 1, y + 2, LIP); }
    y += 5;

    // goodbye
    if (is_hot(MENU_QUIT)) row_hilite(y, ROW);
    icon_paw(PAD, y, is_hot(MENU_QUIT));
    text(&cv, tr(W_QUIT), tx, y + 2, BYE);
    add(MENU_QUIT, 1, y, cw - 1, y + ROW);
}

static int height_needed(void) { return TOP + 4 + (ROW + 1) + 11 + CLOTH + 1 + 11 + TOYS + 1 + ROW * 2 + 5 + ROW + 4 + 3 + 3; }

static void present(void) { menu_plat_present(cv.px, W, H); }

static int spot_at(int x, int y) { for (int i = 0; i < nspot; i++) if (in(spot[i].r, x, y)) return i; return -1; }

static void choose(int id) {
    if (id == MENU_SOUND) { info.sound = !info.sound; app_menu(id, ox, oy); return; }   // flip the switch, stay open
    menu_close();
    app_menu(id, ox, oy);
}

void menu_mouse_move(int x, int y) {
    int s = spot_at(x, y);
    if (s != hot && !(s < 0 && key_nav)) { hot = s; key_nav = false; }
}
void menu_mouse_leave(void) { if (!key_nav) hot = -1; }
void menu_click(int x, int y) { int s = spot_at(x, y); if (s >= 0) { hot = s; choose(spot[s].id); } }
void menu_key(int key, bool shift) {
    if (key == KEY_ESC) { menu_close(); return; }
    if (key == KEY_DOWN || key == KEY_UP || key == KEY_TAB || key == KEY_LEFT || key == KEY_RIGHT) {
        int d = (key == KEY_UP || key == KEY_LEFT || (key == KEY_TAB && shift)) ? -1 : 1;
        hot = hot < 0 ? (d > 0 ? 0 : nspot - 1) : (hot + d + nspot) % nspot; key_nav = true;
        return;
    }
    if ((key == KEY_ENTER || key == KEY_SPACE) && hot >= 0) choose(spot[hot].id);
}
bool menu_hand_cursor(void) { return hot >= 0 && !key_nav; }

// ---- public ----------------------------------------------------------------

void menu_init(void) { cv = canvas_new(MAXW, MAXH); }
bool menu_is_open(void) { return menu_plat_visible(); }
void menu_close(void) { if (menu_plat_visible()) menu_plat_hide(); hot = -1; }

void menu_open(int x, int y, const MenuInfo *mi) {
    info = *mi; rig_palette(&pal, &info.look); ox = x; oy = y;
    {   // where his eyes end (without a hat), and how much room the hat needs above that
        Pose q = pose_stand(); Tail tail = { 0 }; Look bare = info.look; bare.hat = HAT_NONE;
        clear(&pup); rig_draw(&pup, &q, &tail, &bare, OX, OY); outline(&pup, INK);
        int top0 = bounds(&pup).y0;
        clear(&pup); rig_draw(&pup, &q, &tail, &info.look, OX, OY); outline(&pup, INK);
        int top = bounds(&pup).y0;
        line_y = top0 + SHOW; TOP = line_y - top + 1;
    }
    W = width_needed() + 2; H = height_needed();
    cv.w = W; cv.h = H;
    menu_plat_place(x, y, W, H, TOP);
    age = 0; knob = info.sound; hot = -1; key_nav = false; blink_t = 2 + (plat_ticks() % 300) / 100.f;
    compose(); present();
    menu_plat_show();
}

void menu_tick(float dt) {
    if (!menu_plat_visible()) return;
    age += dt;
    if (age > .4f && !menu_plat_focused()) { menu_close(); return; }   // clicked somewhere else
    knob += ((info.sound ? 1 : 0) - knob) * fminf(1, dt * 18);
    if ((blink_t -= dt) < 0) blink_t = 2.5f + (plat_ticks() % 400) / 100.f;
    compose(); present();
}

#include "sound.h"
#include "pet.h"
#include <math.h>
#include <stdlib.h>

#define TAU 6.2831853f
static float *mixbuf; static int total; static u32 seed;

static float noise(void) { seed = seed * 1664525u + 1013904223u; return (float)(int32_t)seed / 2147483648.f; }
static float wave(int shape, float ph) {                // ph in turns
    ph -= floorf(ph);
    switch (shape) {
    case 0: return sinf(ph * TAU);
    case 1: return 4 * fabsf(ph - .5f) - 1;             // triangle
    case 2: return (ph < .5f ? .5f : -.5f) + .25f * sinf(ph * TAU); // rounded square
    default: return sinf(ph * TAU) + .5f * sinf(ph * 2 * TAU) + .33f * sinf(ph * 3 * TAU) + .2f * sinf(ph * 4 * TAU);
    }
}
enum { SINE, TRI, SQUARE, REED };

// A note sliding from f0 to f1 with a soft attack and an exponential tail.
static void tone(float at, float len, float f0, float f1, float vol, int shape, float vib, float decay) {
    int a = (int)(at * RATE), n = (int)(len * RATE); float ph = 0;
    for (int i = 0; i < n && a + i < total; i++) {
        float t = (float)i / RATE, u = (float)i / n;
        float f = f0 * powf(f1 / f0, u) * (1 + vib * sinf(t * TAU * 6.5f));
        ph += f / RATE;
        float env = fminf(1, t * 220) * fminf(1, (1 - u) * 14) * expf(-decay * u);
        mixbuf[a + i] += wave(shape, ph) * vol * env;
    }
}
// Filtered noise; f0/f1 sweep the band.
static void hiss(float at, float len, float f0, float f1, float q, float vol, float decay) {
    int a = (int)(at * RATE), n = (int)(len * RATE); float lo = 0, bd = 0;
    for (int i = 0; i < n && a + i < total; i++) {
        float u = (float)i / n, f = 2 * sinf(TAU / 2 * fminf(f0 * powf(f1 / f0, u), 3600) / RATE);
        lo += f * bd; float hi = noise() - lo - q * bd; bd += f * hi;
        float env = fminf(1, (float)i / 60) * fminf(1, (1 - u) * 10) * expf(-decay * u);
        mixbuf[a + i] += bd * vol * env;
    }
}
static float midi(float n) { return 440 * powf(2, (n - 69) / 12); }

static void tune(void) {
    // sixteen beats of something he definitely did not steal
    const float b = 60 / 132.f;
    static const signed char lead[32] = { 72,0,76,79, 0,76,72,0, 74,0,77,81, 0,79,77,0, 76,0,79,84, 0,83,79,76, 77,76,74,71, 72,0,72,0 };
    static const signed char bass[16] = { 48,55,48,55, 50,57,50,57, 52,55,48,52, 53,55,48,36 };
    for (int i = 0; i < 32; i++) if (lead[i]) tone(i * b / 2, b * .42f, midi(lead[i]), midi(lead[i]), .2f, SQUARE, .004f, 2.2f);
    for (int i = 0; i < 16; i++) {
        tone(i * b, b * .6f, midi(bass[i]), midi(bass[i]), .42f, TRI, 0, 1.6f);
        hiss(i * b + b / 2, .05f, 3400, 3000, .5f, .12f, 3);
        if (i & 1) hiss(i * b, .1f, 1500, 900, .9f, .28f, 4); else tone(i * b, .1f, 150, 50, .5f, SINE, 0, 3);
    }
}

int16_t *sound_render(int id, int *samples) {
    static const float secs[SFXS] = {
        [SFX_BOOP] = .16f, [SFX_PURR] = 1.25f, [SFX_THUD] = .18f, [SFX_WHISTLE_DOWN] = 1.f, [SFX_KNOCK] = .9f, [SFX_WHISTLE] = 4.6f, [SFX_POP] = .12f,
        [SFX_INFLATE] = 1.15f, [SFX_TADA] = .75f, [SFX_SPLASH] = .5f, [SFX_MUNCH] = .4f, [SFX_SAD] = 1.9f, [SFX_TUNE] = 7.5f, [SFX_SNEEZE] = .42f,
        [SFX_HOLE] = .28f, [SFX_ALERT] = .5f, [SFX_PLOP] = .16f, [SFX_UFO] = 3.6f, [SFX_COO] = 1.2f, [SFX_CLICK] = .05f, [SFX_SWISH] = .16f, [SFX_DIZZY] = 1.6f,
        [SFX_STRUM] = 1.7f,
    };
    total = (int)(secs[id] * RATE); seed = 1234567u + (u32)id * 99991u + (u32)rand();
    mixbuf = calloc((size_t)total, sizeof *mixbuf);
    if (!mixbuf) return 0;
    float r = 1 + (rand() % 100 - 50) / 900.f;          // never quite the same twice
    switch (id) {
    case SFX_BOOP: tone(0, .07f, 520 * r, 900 * r, .5f, TRI, 0, .6f); tone(.06f, .09f, 980 * r, 760 * r, .4f, TRI, 0, 2); break;
    case SFX_PURR:
        for (int i = 0; i < total; i++) {               // a raccoon churr: a hum chopped 23 times a second
            float t = (float)i / RATE, u = (float)i / total, chop = .5f + .5f * sinf(t * TAU * 23); chop *= chop;
            float ph = 190 * t + 1.6f * sinf(t * TAU * 2.1f);
            mixbuf[i] = (wave(REED, ph) * .16f + noise() * .025f) * chop * sinf(u * 3.14159f);
        }
        break;
    case SFX_THUD: tone(0, .16f, 170 * r, 55, .8f, SINE, 0, 3); hiss(0, .06f, 700, 300, .8f, .35f, 4); break;
    case SFX_WHISTLE_DOWN: tone(0, .98f, 1500, 260, .32f, SINE, .015f, .3f); tone(0, .98f, 3000, 520, .04f, SINE, .015f, .3f); break;
    case SFX_KNOCK: for (int i = 0; i < 3; i++) { float at = .02f + i * .28f; tone(at, .07f, 430 * r, 360 * r, .6f, SINE, 0, 5); tone(at, .04f, 1150 * r, 1000, .22f, SINE, 0, 6); hiss(at, .015f, 2500, 2000, .8f, .3f, 4); } break;
    case SFX_WHISTLE: {
        static const struct { float at, len, n; } s[] = { {0,.28f,79},{.3f,.22f,81},{.55f,.5f,84},{1.2f,.22f,81},{1.45f,.5f,79},{2.2f,.28f,76},{2.5f,.22f,79},{2.75f,.45f,81},{3.35f,.9f,79} };
        for (unsigned i = 0; i < sizeof s / sizeof *s; i++) { float f = midi(s[i].n); tone(s[i].at, s[i].len, f * .94f, f, .26f, SINE, .012f, .3f); hiss(s[i].at, s[i].len, 2600, 2600, .5f, .012f, .2f); }
        break;
    }
    case SFX_POP: hiss(0, .03f, 2200, 1200, .7f, .9f, 3); tone(0, .07f, 700, 140, .5f, SINE, 0, 3); break;
    case SFX_INFLATE: for (int i = 0; i < 3; i++) { hiss(i * .36f, .3f, 700 + i * 300, 1100 + i * 450, .5f, .16f, .6f); tone(i * .36f, .3f, 300 + i * 90, 360 + i * 110, .05f, TRI, .02f, .4f); } break;
    case SFX_TADA: { static const float n[4] = { 79, 83, 86, 91 }; for (int i = 0; i < 4; i++) { float f = midi(n[i]); tone(i * .07f, i == 3 ? .5f : .16f, f, f, .24f, TRI, i == 3 ? .006f : 0, 2.6f); tone(i * .07f, .12f, f * 2, f * 2, .06f, SINE, 0, 4); } break; }
    case SFX_SPLASH: hiss(0, .3f, 900 * r, 2200, .7f, .22f, 2.5f); for (int i = 0; i < 4; i++) { float f = 420 + (rand() % 500); tone(.05f + i * .09f, .06f, f, f * 1.8f, .16f, SINE, 0, 1); } break;
    case SFX_MUNCH: for (int i = 0; i < 2; i++) { hiss(i * .18f, .05f, 1700 * r, 900, .6f, .42f, 2); hiss(i * .18f + .05f, .07f, 900, 500, .7f, .3f, 3); } break;
    case SFX_SAD: {                                     // wah, wah, waaah
        static const float n[3] = { 67, 65, 62 }, l[3] = { .4f, .4f, .95f }; float at = 0;
        for (int i = 0; i < 3; i++) { float f = midi(n[i]) / 1.5f; tone(at, l[i], f * 1.03f, i == 2 ? f * .86f : f, .2f, REED, i == 2 ? .025f : .006f, .6f); at += l[i] + .05f; }
        break;
    }
    case SFX_TUNE: tune(); break;
    case SFX_SNEEZE: tone(0, .07f, 760, 1250, .25f, TRI, 0, .4f); hiss(.05f, .22f, 3300, 1700, .5f, .55f, 2.5f); tone(.06f, .12f, 1300, 600, .18f, TRI, 0, 2); break;
    case SFX_HOLE: tone(0, .26f, 190, 560, .45f, SINE, 0, .8f); break;
    case SFX_ALERT: tone(0, .07f, 1175, 1175, .22f, SQUARE, 0, .5f); tone(.08f, .38f, 1568, 1568, .24f, SQUARE, .012f, 2.4f); break;
    case SFX_PLOP: tone(0, .12f, 260, 880, .45f, SINE, 0, 1); break;
    case SFX_UFO: for (int i = 0; i < total; i++) { float t = (float)i / RATE, u = (float)i / total; static float ph; if (!i) ph = 0; ph += (520 + 170 * sinf(t * TAU * 3.2f) + 260 * u) / RATE; mixbuf[i] = sinf(ph * TAU) * .2f * sinf(u * 3.14159f); } break;
    case SFX_COO: {
        static const struct { float at, len, f; } s[] = { {0,.16f,430},{.22f,.5f,500},{.78f,.34f,420} };
        for (int k = 0; k < 3; k++) { int a = (int)(s[k].at * RATE), n = (int)(s[k].len * RATE); float ph = 0;
            for (int i = 0; i < n && a + i < total; i++) { float u = (float)i / n, t = (float)i / RATE; ph += s[k].f * (1 + .06f * sinf(u * 3.14f)) / RATE; mixbuf[a + i] += sinf(ph * TAU) * .34f * sinf(u * 3.14159f) * (.7f + .3f * sinf(t * TAU * 27)); } }
        break;
    }
    case SFX_CLICK: tone(0, .035f, 900 * r, 700 * r, .28f, TRI, 0, 3); break;
    case SFX_SWISH: hiss(0, .15f, 700 * r, 2600, .5f, .22f, .8f); break;
    case SFX_DIZZY: for (int i = 0; i < 6; i++) { float f = 2100 + (i % 3) * 260; tone(i * .25f, .07f, f, f * 1.3f, .11f, SINE, 0, .5f); tone(i * .25f + .08f, .07f, f * 1.25f, f, .1f, SINE, 0, .5f); } break;
    case SFX_STRUM: {                                   // one strum down the strings, a different chord each time
        static const signed char chord[4][4] = { { 48, 55, 64, 67 }, { 45, 52, 60, 64 }, { 41, 53, 57, 60 }, { 43, 50, 59, 62 } };
        const signed char *n = chord[rand() % 4];
        for (int i = 0; i < 4; i++) { float f = midi(n[i] + 12); tone(i * .035f, 1.6f - i * .035f, f, f, .16f, TRI, .003f, 5.5f); tone(i * .035f, .5f, f * 2, f * 2, .04f, SINE, 0, 6); }
        hiss(0, .05f, 2600, 1800, .6f, .1f, 3);
        break;
    }
    default: break;
    }
    int16_t *out = malloc((size_t)total * 2);
    if (out) for (int i = 0; i < total; i++) { float v = mixbuf[i] * .8f; v = v > 1 ? 1 : v < -1 ? -1 : v; out[i] = (int16_t)(v * 32000); }
    free(mixbuf); *samples = total;
    return out;
}

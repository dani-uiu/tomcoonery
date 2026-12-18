#include "save.h"
#include "words.h"
#include "pet.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

Save save;
static const uint32_t starter_furniture = 1u << F_LAMP | 1u << F_PICTURE | 1u << F_OLDRUG;
static const int8_t starter_decor[SLOTS] = { -1, F_PICTURE, F_LAMP, -1, F_OLDRUG, -1, -1, -1 };
static const uint32_t starter_hats = 1u << HAT_BEANIE | 1u << HAT_STRAW | 1u << HAT_PARTY | 1u << HAT_FLOWER | 1u << HAT_BOAT;

static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

void save_defaults(void) {
    memset(&save, 0, sizeof save);
    save.size = 1; save.volume = 1; save.mischief = 1; save.lang = lang_guess(); save.hats = starter_hats;
    save.look = (Look){ 0, HAT_NONE, NECK_SCARF, 0 };
    save.seasons = true; save.furniture = starter_furniture; memcpy(save.decor, starter_decor, sizeof save.decor);
    lang = save.lang;
    snprintf(save.name, sizeof save.name, "%s", tr(W_DEFAULT_NAME));
}

void save_parse(FILE *f) {
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '='); if (!eq) continue;
        *eq = 0; char *v = eq + 1; v[strcspn(v, "\r\n")] = 0;
        int n = atoi(v);
        if (!strcmp(line, "name") && *v) snprintf(save.name, sizeof save.name, "%s", v);
        else if (!strcmp(line, "fur")) save.look.fur = clampi(n, 0, FURS - 1);
        else if (!strcmp(line, "hat")) save.look.hat = clampi(n, 0, HATS - 1);
        else if (!strcmp(line, "neck")) save.look.neck = clampi(n, 0, NECKS - 1);
        else if (!strcmp(line, "yarn")) save.look.accent = clampi(n, 0, ACCENTS - 1);
        else if (!strcmp(line, "size")) save.size = clampi(n, 0, 3);
        else if (!strcmp(line, "sound")) save.volume = clampi(n, 0, 2);
        else if (!strcmp(line, "mischief")) save.mischief = clampi(n, 0, 2);
        else if (!strcmp(line, "language")) save.lang = clampi(n, 0, 1);
        else if (!strcmp(line, "hats")) save.hats = (uint32_t)strtoul(v, 0, 10) | starter_hats;
        else if (!strcmp(line, "cotton")) save.cotton = clampi(n, 0, 99);
        else if (!strcmp(line, "rare")) save.rare_seen = (uint32_t)strtoul(v, 0, 10);
        else if (!strcmp(line, "burrow")) save.seen_burrow = n != 0;
        else if (!strcmp(line, "seasons")) save.seasons = n != 0;
        else if (!strcmp(line, "furniture")) save.furniture = (uint32_t)strtoul(v, 0, 10) | starter_furniture;
        else if (!strcmp(line, "decor")) {
            char *s = v;
            for (int i = 0; i < SLOTS && *s; i++) { save.decor[i] = (int8_t)clampi((int)strtol(s, &s, 10), -1, FURNS - 1); while (*s == ',' || *s == ' ') s++; }
        }
        else if (!strcmp(line, "loot")) {
            char *s = v;
            for (int i = 0; i < LOOT && *s; i++) { save.loot[i] = (uint16_t)clampi((int)strtol(s, &s, 10), 0, 9999); while (*s == ',' || *s == ' ') s++; }
        }
    }
    if (!(save.hats >> save.look.hat & 1)) save.look.hat = HAT_NONE;
    for (int i = 0; i < SLOTS; i++) {              // nothing he does not have, nothing in the wrong place, nothing twice
        int f = save.decor[i];
        if (f < 0) continue;
        bool twice = false; for (int j = 0; j < i; j++) twice |= save.decor[j] == f;
        if (!(save.furniture >> f & 1) || furn_kind[f] != slot_kind[i] || twice) save.decor[i] = -1;
    }
    lang = save.lang;
}

void save_emit(FILE *f) {
    fprintf(f, "# Tomcoonery remembers these. Safe to delete; he will start over.\n");
    fprintf(f, "name=%s\nfur=%d\nhat=%d\nneck=%d\nyarn=%d\nsize=%d\nsound=%d\nmischief=%d\nlanguage=%d\nhats=%lu\ncotton=%d\nrare=%lu\nburrow=%d\nloot=",
            save.name, save.look.fur, save.look.hat, save.look.neck, save.look.accent, save.size, save.volume, save.mischief, save.lang,
            (unsigned long)save.hats, save.cotton, (unsigned long)save.rare_seen, save.seen_burrow);
    for (int i = 0; i < LOOT; i++) fprintf(f, i ? ",%u" : "%u", save.loot[i]);
    fprintf(f, "\nseasons=%d\nfurniture=%lu\ndecor=", save.seasons, (unsigned long)save.furniture);
    for (int i = 0; i < SLOTS; i++) fprintf(f, i ? ",%d" : "%d", save.decor[i]);
    fprintf(f, "\n");
}

void save_got(int k) {
    if (k >= THING_FURN) save.furniture |= 1u << (k - THING_FURN);
    else if (k >= THING_HAT) save.hats |= 1u << (k - THING_HAT);
    else if (k >= 0 && save.loot[k] < 9999) save.loot[k]++;
    save_write();
}

// What he remembers between runs: %APPDATA%\Tomcoonery\raccoon.ini on Windows,
// ~/Library/Application Support/Tomcoonery/raccoon.ini on a Mac.
#pragma once
#include "rig.h"
#include <stdint.h>
#include <stdio.h>

typedef struct {
    char name[40];                     // UTF-8
    Look look;
    int size, volume, mischief, lang;  // size 0-3, volume 0-2, mischief CALM..MENACE
    uint32_t hats;                     // bit per hat found
    uint16_t loot[LOOT];               // times each thing was found
    int cotton;                        // lessons learned about cotton candy
    uint32_t rare_seen;
    bool seen_burrow;
} Save;

extern Save save;
void save_defaults(void);
void save_parse(FILE *f);
void save_emit(FILE *f);
// provided by the platform
void save_load(void);
void save_write(void);
bool autostart_get(void);
void autostart_set(bool on);

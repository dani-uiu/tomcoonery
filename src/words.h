// Everything he has to say, in English and Spanish.
#pragma once
#include "art.h"

enum {
    W_APP, W_OPEN, W_SNACK, W_BERRY, W_DONUT, W_COTTON, W_HOME, W_BACK, W_SOUND_ON, W_SOUND_OFF, W_QUIT,
    W_CLOSET, W_STASH, W_FUR, W_YARN, W_SIZE, W_SOUND, W_MISCHIEF, W_STARTUP, W_LANGUAGE, W_NAME_HINT,
    W_SIZE_N, W_SOUND_N = W_SIZE_N + 4, W_MISCHIEF_N = W_SOUND_N + 3, W_ON = W_MISCHIEF_N + 3, W_OFF,
    W_NOT_FOUND, W_EMPTY, W_TAKE_OFF, W_TIMES, W_LANG_NAME, W_DEFAULT_NAME, W_TIP, W_BYE, W_RENAME, W_SNACK_TIP,
    W_SEASONS, W_SEASONS_TIP, W_STARTUP_TIP, W_STARTUP_N, W_DECOR_TIP = W_STARTUP_N + 2, W_DECOR_EMPTY, W_DECOR_NONE,
    W_PLAY, W_PLAY_YARN, W_PLAY_SHELL, W_PLAY_HOLES,
    W_FUR_N, W_YARN_N = W_FUR_N + 8, W_HAT_N = W_YARN_N + 8, W_NECK_N = W_HAT_N + HATS, W_LOOT_N = W_NECK_N + NECKS,
    W_FURN_N = W_LOOT_N + LOOT, W_SLOT_N = W_FURN_N + FURNS, W_COUNT = W_SLOT_N + SLOTS
};

extern int lang;                       // 0 English, 1 Spanish
const char *tr(int id);
int lang_guess(void);

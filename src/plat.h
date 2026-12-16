// The little the shared code needs from the operating system. src/win and
// src/mac each provide these, and the pieces of den.h and menu.h marked
// "provided by the platform".
#pragma once
#include <stdint.h>
#include <stdbool.h>

enum { KEY_OTHER, KEY_ESC, KEY_TAB, KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_ENTER, KEY_SPACE };

uint32_t plat_ticks(void);             // milliseconds since some moment; only differences matter

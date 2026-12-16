// The burrow: a cutaway of his home, and where you dress him and change settings.
// den.c draws it and handles clicks in art pixels; the platform owns the window.
#pragma once
#include <stdbool.h>
#include <stdint.h>

void den_init(void);
void den_open(void);
void den_open_later(float secs);
void den_close(void);
void den_tick(float dt);
bool den_is_open(void);
void den_snow(bool on);                 // winter, and you have seasons on: snow on the grass

// input from the platform, in art pixels from the window's top-left corner
void den_mouse_move(float x, float y);
void den_mouse_leave(void);
void den_mouse_down(float x, float y);
void den_mouse_up(float x, float y);
void den_char(unsigned ch);            // typed text: a code point, '\r' enter, 27 escape, 8 backspace
void den_key(int key, bool shift);     // KEY_* from plat.h
bool den_dragging_window(void);        // the press landed on bare earth: the window follows the pointer
bool den_hand_cursor(void);            // something clickable is under the pointer

// provided by the platform
void den_plat_open(int w, int h, const char *title);   // a borderless window for a w x h art-pixel picture, centred on the pointer's screen
void den_plat_present(const uint32_t *px, int w, int h);
void den_plat_show(void);
void den_plat_raise(void);
void den_plat_close(void);
void den_plat_cursor(float *x, float *y);              // pointer, in the same art pixels as den_mouse_move

// provided by the app
void app_sound(int id);
void app_settings_changed(void);
void app_den_opened(void);
void app_den_closed(void);

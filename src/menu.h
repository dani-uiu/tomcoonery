// The right-click menu: a little paper card he holds up for you.
// menu.c draws it and handles input in art pixels; the platform owns the window.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "rig.h"

enum { MENU_OPEN = 1, MENU_BERRY, MENU_DONUT, MENU_COTTON, MENU_HOME, MENU_SOUND, MENU_QUIT, MENU_YARN, MENU_SHELL, MENU_HOLES };

typedef struct { bool at_home, can_snack, sound, can_play, toy_out; Look look; } MenuInfo;

void menu_init(void);
void menu_open(int x, int y, const MenuInfo *info);    // x, y: the pointer, in screen coordinates
void menu_close(void);
void menu_tick(float dt);
bool menu_is_open(void);

// input from the platform, in art pixels from the card's top-left corner
void menu_mouse_move(int x, int y);
void menu_mouse_leave(void);
void menu_click(int x, int y);
void menu_key(int key, bool shift);   // KEY_* from plat.h
bool menu_hand_cursor(void);

// provided by the platform
void menu_plat_place(int x, int y, int w, int h, int top);  // size the window for w x h art pixels, with art row `top` level with the pointer
void menu_plat_present(const uint32_t *px, int w, int h);
void menu_plat_show(void);          // show it and take the keyboard
void menu_plat_hide(void);
bool menu_plat_visible(void);
bool menu_plat_focused(void);       // false once you click somewhere else

// provided by the app
void app_menu(int id, int x, int y);

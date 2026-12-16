// Pieces of the Windows side that talk to each other.
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdbool.h>
#include "../gfx.h"

void den_win_init(HINSTANCE inst);
bool den_owns(HWND h);
void menu_win_init(HINSTANCE inst);
bool menu_owns(HWND h);

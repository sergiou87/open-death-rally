#ifndef POPUP_H
#define POPUP_H

#include "drally.h"

extern char item_description_lines[5][6][40];
extern char engine_installed_lines[4][6][40];
extern char tire_installed_lines[4][6][40];
extern char armor_installed_lines[4][6][40];
extern char tire_upgrade_lines[4][6][40];
extern char armor_upgrade_lines[4][6][40];
extern char upgrade_limit_lines[3][6][40];

/* Preserve the original expanded calls instead of adding a runtime helper. */
#define DRAW_SHOP_ROWS(lines) do { \
    draw_menu_text((lines)[0], 124 * 640 + 170); \
    draw_menu_text((lines)[1], 140 * 640 + 170); \
    draw_menu_text((lines)[2], 156 * 640 + 170); \
    draw_menu_text((lines)[3], 172 * 640 + 170); \
    draw_menu_text((lines)[4], 188 * 640 + 170); \
    draw_menu_text((lines)[5], 204 * 640 + 170); \
} while (0)

extern char shop_popup_lines[16][6][40];

#endif

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "profile.h"

int center_record_text(const char *text);
int center_notice_text(const char *text);

unsigned gen_u4(void);
#pragma aux gen_u4 = "" value [ecx] modify exact [ecx];
void use_u4(unsigned x);
#pragma aux use_u4 = "" parm nomemory [ecx] modify exact [ecx];
int shopprof_id_eax(int x);
#pragma aux shopprof_id_eax = "" parm nomemory [eax] value [eax] modify nomemory exact [];
#define U4() use_u4(gen_u4())

void draw_shop_profile(void)
{
    char text[20], num[20];
    int i, width;
    unsigned char *destination, *picture;

    copy_menu_frame_words(menu_screen_buffer + 125 * 640 + 544, status_panel_base, 96, 224);
    copy_menu_frame_words(menu_screen_buffer + 141 * 640 + 544,
                          shop_item_graphics[player_profiles[current_profile].car_model], 96, 64);
    strcpy(text, player_profiles[current_profile].name);
    strupr(text);
    draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                     126 * 640 + 544 + center_record_text(text));
    if (player_profiles[current_profile].money > 9999999)
        player_profiles[current_profile].money = 9999999;
    itoa(player_profiles[current_profile].money, num, 10);
    strcpy(text, "$");
    strcat(text, num);
    draw_bitmap_text(small_font_white, notice_font_widths, text,
                     205 * 640 + 544 + shopprof_id_eax(shopprof_id_eax(center_notice_text(text))));
    U4();
    itoa(car_engine_speeds_mph[player_profiles[current_profile].car_model][
             player_profiles[current_profile].engine_level], num, 10);
    strcpy(text, "");
    if (strlen(num) == 2)
        strcpy(text, " ");
    strcat(text, num);
    draw_bitmap_text(medium_font_graphic, record_font_widths, text, 319 * 640 + 608);
    itoa(player_profiles[current_profile].rank, num, 10);
    strcpy(text, "");
    if (strlen(num) == 1)
        strcpy(text, " ");
    strcat(text, "#");
    strcat(text, num);
    draw_bitmap_text(medium_font_graphic, record_font_widths, text, 334 * 640 + 608);
    for (i = 0; i < 5; ++i) {
        memset(menu_screen_buffer + (306 + i) * 640 + 548, 63,
               ceil(player_profiles[current_profile].damage * 0.44));
    }
    itoa(player_profiles[current_profile].damage, num, 10);
    strcpy(text, num);
    width = 0;
    for (i = 0; i < strlen(text); ++i)
        width += (unsigned char)notice_font_widths[(unsigned char)text[i] - 30];
    draw_bitmap_text(small_font_white, notice_font_widths, text, 302 * 640 + 623 - width);
    for (i = 0; i < car_specifications[player_profiles[current_profile].car_model].engine_levels; ++i) {
        destination = menu_screen_buffer + 233 * 640 + 547 + i * 23;
        picture = status_pip_graphic + 800;
        copy_menu_frame_words(destination, picture, 20, 10);
    }
    for (i = 0; i < car_specifications[player_profiles[current_profile].car_model].tire_levels; ++i) {
        destination = menu_screen_buffer + 257 * 640 + 547 + i * 23;
        picture = status_pip_graphic + 800;
        copy_menu_frame_words(destination, picture, 20, 10);
    }
    for (i = 0; i < car_specifications[player_profiles[current_profile].car_model].armor_levels; ++i) {
        picture = status_pip_graphic + 800;
        destination = menu_screen_buffer + 281 * 640 + 547 + i * 23;
        copy_menu_frame_words(destination, picture, 20, 10);
    }
    U4(); U4();
    for (i = 0; i < player_profiles[current_profile].engine_level; ++i) {
        destination = menu_screen_buffer + 233 * 640 + 547 + i * 23;
        picture = status_pip_graphic + i * 200;
        copy_menu_frame_words(destination, picture, 20, 10);
    }
    U4();
    for (i = 0; i < player_profiles[current_profile].tire_level; ++i) {
        destination = menu_screen_buffer + 257 * 640 + 547 + i * 23;
        picture = status_pip_graphic + i * 200;
        copy_menu_frame_words(destination, picture, 20, 10);
    }
    for (i = 0; i < player_profiles[current_profile].armor_level; ++i) {
        destination = menu_screen_buffer + 281 * 640 + 547 + i * 23;
        picture = status_pip_graphic + i * 200;
        copy_menu_frame_words(destination, picture, 20, 10);
    }
}

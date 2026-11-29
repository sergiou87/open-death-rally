#include <string.h>

#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "profile.h"

#ifdef RACE_OFFER_DATA
unsigned char race_track_choices[3];
#else
void draw_race_offers(void)
{
    memcpy(menu_screen_buffer + 367 * 640, menu_background + 367 * 640, 16 * 640);
    restore_menu_panel(0, 371, 639, 109);
    draw_lower_menu_items();
    copy_menu_frame_words(menu_screen_buffer + 128 * 640 + 32,
                           track_snapshots[race_track_choices[0]], 128, 112);
    copy_menu_frame_words(menu_screen_buffer + 128 * 640 + 192,
                           track_snapshots[race_track_choices[1]], 128, 112);
    copy_menu_frame_words(menu_screen_buffer + 128 * 640 + 352,
                           track_snapshots[race_track_choices[2]], 128, 112);
    draw_bitmap_text(small_font_white, notice_font_widths, "$750", 224 * 640 + 73);
    draw_bitmap_text(small_font_white, notice_font_widths, "$3000", 224 * 640 + 226);
    draw_bitmap_text(small_font_white, notice_font_widths, "$12000", 224 * 640 + 383);
    draw_menu_box(22, 256, 148, 105, 1);
    draw_menu_box(182, 256, 148, 105, 1);
    draw_menu_box(342, 256, 148, 105, 1);
    copy_menu_frame_pixels(menu_screen_buffer + 80 * 640, enter_name_graphic, 640, 32);
    draw_shop_profile();
}
#endif

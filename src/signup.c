#include <stdlib.h>

#include "assets.h"
#include "blit.h"
#include "drally.h"

void draw_race_signup_slots(void)
{
    char label[3];
    int gap, first_row, row_step, slot;
    int count = 4;

    if (multiplayer_enabled)
        count = signup_player_count;
    slot = count * 79;
    gap = (350 - slot) / (count + 1);
    first_row = 108 + gap;
    row_step = 79 + gap;
    for (slot = 0; slot < count; ++slot) {
        copy_menu_frame_pixels(menu_screen_buffer + (first_row + row_step * slot) * 640 + 389,
                               placing_banner_graphic, 202, 74);
        itoa(slot + 1, label, 10);
        if (slot == 0)
            draw_bitmap_text(big_font_white, help_font_widths, label,
                             (first_row + 7 + row_step * slot) * 640 + 401);
        else
            draw_bitmap_text(big_font_white, help_font_widths, label,
                             (first_row + 7 + row_step * slot) * 640 + 396);
    }
}

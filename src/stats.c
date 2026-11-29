#include <string.h>

#include "assets.h"
#include "drally.h"
#include "fixed.h"
#include "palette.h"

void show_current_statistics(void)
{
    int gain, color, level, fade_out, fade_in;

    prepare_profile_menu_palette();
    fade_out = 100 << 16;
    for (level = 50; level >= 0; --level) {
        wait_for_tick();
        if (level % 2)
            draw_menu_selection_marker(1);
        gain = fade_out;
        for (color = 0; color < 96; ++color)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], gain) + 32768) >> 16),
                (unsigned char)color);
        color = 128;
        gain = fade_out;
        for (; color < 256; ++color)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], gain) + 32768) >> 16),
                (unsigned char)color);
        fade_out -= 2 << 16;
    }

    read_extended_key();
    read_key();
    show_statistics_screen(2);
    memcpy(menu_screen_buffer, menu_background, 0x4b000);
    draw_menu_section(0, 0);
    draw_menu_section(1, 1);
    restore_menu_panel(0, 371, 639, 109);
    if (multiplayer_enabled) {
        draw_bitmap_text(small_font_yellow, notice_font_widths, "press   to enter chat mode", 0x390a3);
        draw_bitmap_text(small_font_white, notice_font_widths, "F1", 0x390d9);
    }
    draw_lower_menu_items();
    present_title_buffer();
    prepare_profile_menu_palette();
    level = 0;
    fade_in = 0;
    for (; level < 50; ++level) {
        wait_for_tick();
        if (level % 2)
            draw_menu_selection_marker(1);
        gain = fade_in;
        for (color = 0; color < 96; ++color)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], gain) + 32768) >> 16),
                (unsigned char)color);
        color = 128;
        gain = fade_in;
        for (; color < 256; ++color)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], gain) + 32768) >> 16),
                (unsigned char)color);
        fade_in += 2 << 16;
    }
    read_extended_key();
    read_key();
}

#include "assets.h"
#include "blit.h"
#include "drally.h"

void draw_compact_menu_border(int x, int y, int width, int height)
{
    int position;
    int row;
    unsigned char *destination, *source;
    row = y * 640;
    copy_menu_frame_pixels(menu_screen_buffer + row + x, shop_selector_frame, 24, 12);
    source = shop_selector_frame + 576;
    destination = menu_screen_buffer + row + x + width - 24;
    copy_menu_frame_pixels(destination, source, 24, 12);
    row = (y + height - 12) * 640;
    destination = menu_screen_buffer + row + x;
    copy_menu_frame_pixels(destination, shop_selector_frame + 1152 + (24 - 12) * 24,
                           24, 12);
    destination = menu_screen_buffer + row + x + width - 24;
    copy_menu_frame_pixels(destination, shop_selector_frame + 1728 + (24 - 12) * 24,
                           24, 12);
    for (position = 0; position < width - 48; ++position)
        *(menu_screen_buffer + (y + 2) * 640 + x + position + 24) = 22;
    for (position = 0; position < width - 48; ++position)
        *(menu_screen_buffer + (y + height - 3) * 640 + x + position + 24) = 22;
    for (position = 0; position < height - 48; ++position)
        *(menu_screen_buffer + (y + position + 24) * 640 + x + 2) = 22;
    for (position = 0; position < height - 48; ++position)
        *(menu_screen_buffer + (y + position + 24) * 640 + x + width - 3) = 22;
}

void draw_menu_border(int x, int y, int width, int height)
{
    int position;
    int row;
    unsigned char *destination, *source;
    row = y * 640;
    copy_menu_frame_pixels(menu_screen_buffer + row + x, shop_selector_frame, 24, 24);
    source = shop_selector_frame + 576;
    destination = menu_screen_buffer + row + x + width - 24;
    copy_menu_frame_pixels(destination, source, 24, 24);
    row = (y + height - 24) * 640;
    destination = menu_screen_buffer + row + x;
    copy_menu_frame_pixels(destination, shop_selector_frame + 1152 + (24 - 24) * 24,
                           24, 24);
    destination = menu_screen_buffer + row + x + width - 24;
    copy_menu_frame_pixels(destination, shop_selector_frame + 1728 + (24 - 24) * 24,
                           24, 24);
    for (position = 0; position < width - 48; ++position)
        *(menu_screen_buffer + (y + 2) * 640 + x + position + 24) = 22;
    for (position = 0; position < width - 48; ++position)
        *(menu_screen_buffer + (y + height - 3) * 640 + x + position + 24) = 22;
    for (position = 0; position < height - 48; ++position)
        *(menu_screen_buffer + (y + position + 24) * 640 + x + 2) = 22;
    for (position = 0; position < height - 48; ++position)
        *(menu_screen_buffer + (y + position + 24) * 640 + x + width - 3) = 22;
}

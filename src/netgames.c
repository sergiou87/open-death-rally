#include <stdlib.h>
#include <string.h>

#include "assets.h"
#include "drally.h"
#include "network.h"

#ifdef NETGAME_DATA
struct NetGameAdvertisement network_game_ads[4];
#else
void draw_network_game_list(int x, int y, int selected)
{
    int row;
    char text[80], number[80];

    draw_menu_box(x, y, 450, 269, 1);
    draw_bitmap_text(small_font_gray, notice_font_widths,
                     "Looking for netgames, press enter to join...", (y + 13) * 640 + x + 20);
    for (row = 0; row < 4; ++row) {
        itoa(row + 1, text, 10);
        strcat(text, ". ");
        if (selected == row)
            draw_bitmap_text(small_font_white, notice_font_widths, text,
                             ((y + 41 + row * 52) * 640 + x + 40) - measure_text(text));
        else
            draw_bitmap_text(small_font_yellow, notice_font_widths, text,
                             ((y + 41 + row * 52) * 640 + x + 40) - measure_text(text));
        if (strlen(network_game_ads[row].host) > 0
                && (unsigned char)network_game_ads[row].host[0] != 255) {
            strcpy(text, network_game_ads[row].host);
            strcat(text, "'s game");
            strcat(text, network_game_ads[row].weapons ? " with " : " without ");
            strcat(text, "weapons");
            if (selected == row)
                draw_bitmap_text(small_font_white, notice_font_widths, text, ((y + 41 + row * 52) * 640 + x + 32));
            else
                draw_bitmap_text(small_font_yellow, notice_font_widths, text, ((y + 41 + row * 52) * 640 + x + 32));
            strcpy(text, "Selected tracks: ");
            itoa(network_game_ads[row].track_count, number, 10);
            strcat(text, number);
            draw_bitmap_text(small_font_yellow, notice_font_widths, text, ((y + 57 + row * 52) * 640 + x + 32));
            strcpy(text, "Starting money: $");
            strcat(text, network_game_ads[row].money);
            draw_bitmap_text(small_font_yellow, notice_font_widths, text, ((y + 73 + row * 52) * 640 + x + 32));
        }
        if ((unsigned char)network_game_ads[row].host[0] == 255) {
            draw_bitmap_text(small_font_yellow, notice_font_widths, "--", ((y + 41 + row * 52) * 640 + x + 32));
            strcpy(text, "The netgame is already in use!");
            draw_bitmap_text(small_font_yellow, notice_font_widths, text, ((y + 57 + row * 52) * 640 + x + 32));
            draw_bitmap_text(small_font_yellow, notice_font_widths, "--", ((y + 73 + row * 52) * 640 + x + 32));
        }
    }
    present_menu_buffer();
}
#endif

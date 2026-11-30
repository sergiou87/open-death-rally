#include <stdlib.h>
#include <string.h>

#include "assets.h"
#include "drally.h"
#include "glyphs.h"
#include "controls.h"
#include "network.h"
#include "profile.h"

/* Same runtime memset, declared as clobbering ECX so Watcom keeps the
   following register load after the call, as in the original. */
void *clear_ring(void *, int, unsigned);
#pragma aux clear_ring "memset_" parm [eax] [edx] [ebx] modify [ecx];

void wait_serial_game(void)
{
    char money_text[8];
    struct SerialGameSettings *settings;
    unsigned char *acknowledgment, *cursor;
    int item, key;
    int connected;

    settings = allocate_memory(sizeof(*settings));
    acknowledgment = allocate_memory(1);
    /* The original sends the acknowledgment byte without initializing it. */
    memcpy(menu_screen_buffer + 105 * 640, menu_background + 105 * 640, 262 * 640);
    draw_menu_section(0, 0);
    draw_menu_section(2, 0);
    draw_menu_box(151, 197, 334, 65, 1);
    draw_bitmap_text(small_font_white, notice_font_widths, "Waiting for remote player...",
                     210 * 640 + 191);
    {
        char prompt[48];
        format_press_action_prompt(prompt, sizeof(prompt), "Press ", INPUT_ACTION_BACK, "ESC", " to abort");
        draw_bitmap_text(small_font_white, notice_font_widths, prompt,
                         227 * 640 + 191);
    }
    present_menu_buffer();
    clear_ring(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
    connected = 1;
    while (!menu_cancel_requested) {
        key = read_key();
        update_menu_frame();
        update_menu_frame();
        draw_confirmation_marker(166, 216);
        if (read_network_message((unsigned char *)settings, 11)) {
            clear_menu_square(166, 216);
            cursor = (unsigned char *)settings;
            for (item = 0; item < 7; ++item)
                money_text[item] = *cursor++;
            selected_track_count = settings->track_count;
            cursor = (unsigned char *)settings;
            for (item = 0; item < 9; ++item) {
                selected_tracks[item] = cursor[8];
                ++cursor;
            }
            discounted_repairs = settings->weapons;
            starting_money = atoi(money_text);
            write_network_message(acknowledgment, connected, 10);
            free_memory(acknowledgment);
            free_memory(settings);
            memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
            multiplayer_enabled = connected;
            configured_racer_count = 2;
            signup_player_count = 2;
            initialize_multiplayer_game(starting_money);
            enter_shop();
            racing_menu_reveal_pending = connected;
            key = connected;
        }
        if (key == KEY_ESC)
            break;
    }
    /* Abort paths leave both allocations live, matching the original. */
}

#include <string.h>

#include "assets.h"
#include "drally.h"
#include "palette.h"
#include "profile.h"

void run_racing_menu(void)
{
    int choice, accepted, state, answer;

    racing_menu_reveal_pending = 0;
    choice = 0;
    while (choice != -1) {
        if (racing_menu_exit)
            return;
        memcpy(menu_screen_buffer + 0xe600, menu_background + 0xe600, 0x2af80);
        draw_menu_section(0, 0);
        draw_menu_section(1, 1);
        if (!racing_menu_reveal_pending) {
            present_title_buffer();
        } else {
            menu_screen_buffer = menu_primary_buffer;
            wipe_menu_background();
            present_title_buffer();
            racing_menu_reveal_pending = 0;
        }
        choice = select_menu_item(1);
        switch (choice) {
        case 0:
            accepted = 1;
            if (!strcmp(new_game_label, "Start A New Game")) {
                draw_menu_section(1, 0);
                accepted = configure_new_game(1);
                if (accepted) {
                    menu_item_enabled[0][1] = 0;
                    menu_item_enabled[1][1] = 1;
                    menu_item_enabled[1][2] = 1;
                    menu_item_enabled[1][4] = 1;
                    menu_selection[0] = menu_selection[1] = menu_selection[2] = menu_selection[3] = 1;
                    state = player_profiles[current_profile].car_color;
                    reset_menu_state();
                    player_profiles[current_profile].car_color = state;
                    apply_menu_palette();
                    game_menu_ready = 1;
                    strcpy(new_game_label, "Enter The Shop");
                    menu_item_enabled[1][1] = 1;
                    strcpy(start_racing_label, "Continue Racing");
                }
            }
            if (accepted) {
                enter_shop();
                racing_menu_reveal_pending = 1;
            }
            break;
        case 1:
            draw_menu_section(1, 0);
            draw_menu_box(170, 220, 300, 80, 1);
            draw_bitmap_text(small_font_white, notice_font_widths, "End current game?", 0x23ae8);
            accepted = 1;
            answer = confirm_menu_action(180, 258, 1, &accepted);
            if (accepted && answer) {
                menu_item_enabled[0][1] = 1;
                menu_item_enabled[1][1] = 0;
                menu_item_enabled[1][2] = 0;
                menu_item_enabled[1][4] = 0;
                menu_selection[0] = menu_selection[1] = menu_selection[2] = menu_selection[3] = 0;
                strcpy(new_game_label, "Start A New Game");
                strcpy(start_racing_label, "Start Racing");
                reset_menu_state();
                apply_menu_palette();
                game_menu_ready = 1;
                menu_layouts[1].selection = 0;
            }
            break;
        case 2:
            show_current_statistics();
            break;
        case 3:
            if (load_game_menu()) {
                enter_shop();
                racing_menu_reveal_pending = 1;
            }
            break;
        case 4:
            save_game_menu();
            break;
        case 5:
            menu_layouts[1].selection = 0;
            choice = -1;
            while (!menu_item_enabled[1][menu_layouts[1].selection]) {
                if (menu_layouts[1].selection < menu_layouts[1].item_count - 1)
                    ++menu_layouts[1].selection;
                else
                    menu_layouts[1].selection = 0;
            }
            break;
        }
    }
    R4();
}

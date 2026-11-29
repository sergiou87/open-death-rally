#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "assets.h"
#include "drally.h"
#include "profile.h"
#include "rotbyte.h"

struct LoadMenuFiles {
    char filename[15];
    unsigned char present[9];
};

int load_game_menu(void)
{
    struct LoadMenuFiles files;
    char number[2];
    int slot, choice, selected, key;
    FILE *stream;

    for (slot = 0; slot < 8; ++slot) {
        menu_item_enabled[5][slot] = 1;
        strcpy(menu_labels[5][slot], "Empty Slot");
        strcpy(files.filename, "DR.SG");
        itoa(slot, number, 10);
        strcat(files.filename, number);
        files.present[slot + 1] = 0;
        if (get_file_length(files.filename) > 0) {
            files.present[slot + 1] = 1;
            read_saved_game_label((unsigned char *)menu_labels[5][slot], files.filename);
        }
    }
    strcpy(menu_labels[5][7], "Quicksave Slot");
    selected = -1;
    do {
        memcpy(menu_screen_buffer + 0x10680, menu_background + 0x10680, 0x28f00);
        draw_menu_section(0, 0);
        draw_menu_section(1, 0);
        draw_menu_section(5, 1);
        present_menu_buffer();
        choice = select_menu_item(5);
        /* Cancellation probes unused entry zero before testing the selection. */
        if (!files.present[choice + 1] && choice != -1)
            play_sound_effect(1, 29, 0, menu_sound_volume, sound_effect_pitches[30], MIXER_PAN_CENTER);
        if (choice >= 0 && choice <= 7 && files.present[choice + 1] == 1) {
            selected = choice;
            choice = -1;
        }
    } while (choice != -1);
    if (selected >= 0) {
        menu_item_enabled[0][1] = 0;
        menu_item_enabled[1][1] = 1;
        menu_item_enabled[1][2] = 1;
        strcpy(menu_labels[1][0], "Enter The Shop");
        menu_item_enabled[1][4] = 1;
        menu_selection[0] = menu_selection[1] = menu_selection[2] = menu_selection[3] = 0;
        game_menu_ready = 0;
        player_is_leader = 0;
        strcpy(menu_labels[0][0], "Continue Racing");
        saved_game_buffer = allocate_memory(2179);
        memset(saved_game_buffer, 0, 2179);
        strcpy(files.filename, "DR.SG");
        itoa(selected, number, 10);
        strcat(files.filename, number);
        stream = fopen(files.filename, "rb");
        fread(saved_game_buffer, 2179, 1, stream);
        fclose(stream);
        key = saved_game_buffer[0];
        for (slot = 1; slot < 2179; ++slot) {
            rotate_byte_left(saved_game_buffer + slot, slot % 6);
            saved_game_buffer[slot] -= (unsigned char)(slot * 17);
            saved_game_buffer[slot] += key;
        }
        current_profile = saved_game_buffer[1];
        discounted_repairs = saved_game_buffer[2];
        game_difficulty = saved_game_buffer[3];
        memcpy(player_profiles, saved_game_buffer + 19, 20 * sizeof(*player_profiles));
        free_memory(saved_game_buffer);
        race_availability[0] = player_profiles[current_profile].market_items[0] != 8;
        race_availability[1] = player_profiles[current_profile].market_items[1] != 1;
        race_availability[2] = player_profiles[current_profile].market_items[2] != 1;
        race_availability[3] = player_profiles[current_profile].market_items[3] != 1;
        show_centered_notice("Game Loaded.");
        return 1;
    }
    return 0;
}

int gen_eax(void);
#pragma aux gen_eax = "" parm nomemory [] value [eax] modify exact [eax];
void sink_eax(int v);
#pragma aux sink_eax = "" parm nomemory [eax] modify exact [eax];
#define R4() sink_eax(gen_eax())

void save_game_menu(void)
{
    char label[16], filename[16], number[2];
    int size, slot, choice, selected, key;
    FILE *stream;

    for (slot = 0; slot < 8; ++slot) {
        menu_item_enabled[5][slot] = 1;
        strcpy(menu_labels[5][slot], "Empty Slot");
        strcpy(filename, "DR.SG");
        itoa(slot, number, 10);
        strcat(filename, number);
        if (get_file_length(filename) > 0)
            read_saved_game_label((unsigned char *)menu_labels[5][slot], filename);
    }
    strcpy(menu_labels[5][7], "Quicksave Slot");
    selected = -1;
    do {
        memcpy(menu_screen_buffer + 0x10680, menu_background + 0x10680, 0x28f00);
        draw_menu_section(0, 0);
        draw_menu_section(1, 0);
        draw_menu_section(5, 1);
        present_menu_buffer();
        choice = select_menu_item(5);
        if (choice >= 0 && choice <= 7) {
            draw_menu_section(5, 0);
            draw_menu_box(120, 275, 390, 70, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Enter the name of save game?", 0x2c182);
            present_title_buffer();
            if (strcmp(menu_labels[5][choice], "Empty Slot"))
                strcpy(label, menu_labels[5][choice]);
            else
                strcpy(label, "");
            if (edit_save_label(label, 130, 298, input_printable_characters, 15, 320, 1, 1, 0)) {
                selected = choice;
                choice = -1;
            }
        }
    } while (choice != -1);
    if (selected >= 0) {
        size = 2179;
        saved_game_buffer = allocate_memory(size);
        memset(saved_game_buffer, 0, size);
        key = rand() % 255;
        saved_game_buffer[0] = key;
        saved_game_buffer[1] = current_profile;
        saved_game_buffer[2] = discounted_repairs;
        saved_game_buffer[3] = game_difficulty;
        for (slot = 0; slot < strlen(label); ++slot)
            saved_game_buffer[slot + 4] = label[slot];
        memcpy(saved_game_buffer + 19, player_profiles, 20 * sizeof(*player_profiles));
        for (slot = 1; slot < size; ++slot) {
            saved_game_buffer[slot] -= (unsigned char)key;
            saved_game_buffer[slot] += (unsigned char)(slot * 17);
            rotate_byte_right(saved_game_buffer + slot, slot % 6);
        }
        strcpy(filename, "DR.SG");
        itoa(selected, number, 10);
        strcat(filename, number);
        stream = fopen(filename, "wb");
        fwrite(saved_game_buffer, size, 1, stream);
        fclose(stream);
        free_memory(saved_game_buffer);
        draw_menu_section(0, 0);
        draw_menu_section(1, 0);
        draw_menu_section(5, 0);
        show_centered_notice("Game Saved.");
        strcpy(menu_labels[5][7], "Quicksave Slot");
    }
    R4(); R4(); R4(); R4();
}

#include "drally.h"
#include "anim.h"
#include "profile.h"

/* One-based sample slots: these are fixed-point pitches, not code pointers. */
int sound_effect_pitches[33] = {
    0, 0, 0, 0, 0x28000, 0x28000, 0x28000, 0,
    0, 0, 0x28000, 0x28000, 0x28000, 0x28000, 0, 0,
    0x28000, 0x28000, 0x28000, 0, 0, 0, 0x28000, 0x28000,
    0x25500, 0x28000, 0x28000, 0x28000, 0x28000, 0x28000, 0x28000, 0x28000,
    0x28000
};

#define UI_ZEROS16 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
#define UI_ONES16  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1

unsigned char input_hexadecimal_characters[256] = {
    UI_ZEROS16, UI_ZEROS16, UI_ZEROS16,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    UI_ZEROS16,
    0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
unsigned char input_decimal_characters[256] = {
    UI_ZEROS16, UI_ZEROS16, UI_ZEROS16,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};
unsigned char input_comma_decimal_characters[256] = {
    UI_ZEROS16, UI_ZEROS16,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};
unsigned char input_two_to_four_characters[256] = {
    UI_ZEROS16, UI_ZEROS16, UI_ZEROS16,
    0, 0, 1, 1, 1
};
unsigned char input_printable_characters[256] = {
    UI_ZEROS16, UI_ZEROS16,
    UI_ONES16, UI_ONES16, UI_ONES16, UI_ONES16, UI_ONES16,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};

int animation_block_remaining = 0;
int animation_bits_remaining = 0;
int animation_input_offset = 0;
int animation_output_offset = 0;

char track_names[18][15] = {
    "Suburbia",
    "Downtown",
    "Utopia",
    "Rock Zone",
    "Snake Alley",
    "Oasis",
    "Velodrome",
    "Holocaust",
    "Bogota",
    "West End",
    "Newark",
    "Complex",
    "Hell Mountain",
    "Desert Run",
    "Palm Side",
    "Eidolon",
    "Toxic Dump",
    "Borneo"
};

unsigned char track_selection_order[18] = {
    0, 7, 5, 3, 4, 2, 8, 1, 6,
    9, 16, 14, 12, 13, 11, 17, 10, 15
};

int previous_race_tracks[3] = {-1, -1, -1};

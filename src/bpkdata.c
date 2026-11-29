#include "drally.h"

#pragma pack(push, 1)
struct BpkDictionaryEntry {
    unsigned short prefix;
    unsigned char suffix;
};
#pragma pack(pop)

struct BpkDictionaryEntry bpk_dictionary[4096] = {{0}};
unsigned short bpk_code_masks[4] = {0x1ff, 0x3ff, 0x7ff, 0xfff};
unsigned bpk_stack_depth = 0;
unsigned bpk_bit_offset = 0;
unsigned bpk_code_width = 9;
unsigned short bpk_code_limit = 0x200;
unsigned short bpk_previous_code = 0;
unsigned short bpk_walk_code = 0;
unsigned short bpk_input_code = 0;
unsigned short bpk_next_code = 0x102;
unsigned char bpk_first_character = 0;
unsigned char bpk_previous_character = 0;
const unsigned char *bpk_input = 0;
unsigned char *bpk_output = 0;
unsigned bpk_output_count = 0;
int bpk_decoded_count = 0;
int bpk_skip_count = 0;
int bpk_output_limit = 0;
unsigned char bpk_slice_finished = 0;

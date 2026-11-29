/*
 * Portable C implementation of BPK LZW decompressor (src/bpk.s).
 */
#include <stdint.h>

#pragma pack(push, 1)
struct BpkDictionaryEntry {
    unsigned short prefix;
    unsigned char suffix;
};
#pragma pack(pop)

extern struct BpkDictionaryEntry bpk_dictionary[4096];
extern unsigned short bpk_code_masks[4];
extern unsigned bpk_stack_depth;
extern unsigned bpk_bit_offset;
extern unsigned bpk_code_width;
extern unsigned short bpk_code_limit;
extern unsigned short bpk_previous_code;
extern unsigned short bpk_walk_code;
extern unsigned short bpk_input_code;
extern unsigned short bpk_next_code;
extern unsigned char bpk_first_character;
extern unsigned char bpk_previous_character;
extern const unsigned char *bpk_input;
extern unsigned char *bpk_output;
extern unsigned bpk_output_count;
extern int bpk_decoded_count;
extern int bpk_skip_count;
extern int bpk_output_limit;
extern unsigned char bpk_slice_finished;

static unsigned short bpk_read_code_c(void)
{
    unsigned bit_pos = bpk_bit_offset;
    unsigned byte_pos = bit_pos >> 3;
    unsigned bit_shift = bit_pos & 7u;
    uint32_t raw;

    bpk_bit_offset = bit_pos + bpk_code_width;
    raw = (uint32_t)bpk_input[byte_pos]
        | ((uint32_t)bpk_input[byte_pos + 1] << 8)
        | ((uint32_t)bpk_input[byte_pos + 2] << 16);
    return (unsigned short)((raw >> bit_shift) & bpk_code_masks[bpk_code_width - 9]);
}

static unsigned char bpk_ror3(unsigned char value)
{
    return (unsigned char)((value >> 3) | (value << 5));
}

void bpk_decode(void *destination, const void *packed)
{
    unsigned char stack[4096];

    bpk_input = (const unsigned char *)packed;
    bpk_output = (unsigned char *)destination;
    bpk_bit_offset = 0;
    bpk_stack_depth = 0;
    bpk_output_count = 0;
    bpk_code_width = 9;
    bpk_code_limit = 0x200;
    bpk_next_code = 0x102;

    for (;;) {
        unsigned short code = bpk_read_code_c();

        if (code == 0x100) {
            break;
        }
        if (code == 0x101) {
            bpk_code_width = 9;
            bpk_code_limit = 0x200;
            bpk_next_code = 0x102;
            code = bpk_read_code_c();
            bpk_walk_code = code;
            bpk_previous_code = code;
            bpk_first_character = (unsigned char)code;
            bpk_previous_character = (unsigned char)code;
            bpk_output[bpk_output_count++] = bpk_ror3((unsigned char)code);
            continue;
        }

        bpk_walk_code = code;
        bpk_input_code = code;
        if ((short)code >= (short)bpk_next_code) {
            bpk_walk_code = bpk_previous_code;
            stack[bpk_stack_depth++] = bpk_previous_character;
        }
        while ((short)bpk_walk_code > 0xff) {
            stack[bpk_stack_depth++] = bpk_dictionary[bpk_walk_code].suffix;
            bpk_walk_code = bpk_dictionary[bpk_walk_code].prefix;
        }
        bpk_previous_character = (unsigned char)bpk_walk_code;
        bpk_first_character = (unsigned char)bpk_walk_code;
        stack[bpk_stack_depth++] = bpk_first_character;

        while (bpk_stack_depth > 0) {
            unsigned char ch = stack[--bpk_stack_depth];
            bpk_output[bpk_output_count++] = bpk_ror3(ch);
        }

        bpk_dictionary[bpk_next_code].prefix = bpk_previous_code;
        bpk_dictionary[bpk_next_code].suffix = bpk_first_character;
        bpk_next_code++;
        bpk_previous_code = bpk_input_code;

        if ((short)bpk_next_code >= (short)bpk_code_limit && bpk_code_width != 12) {
            bpk_code_width++;
            bpk_code_limit = (unsigned short)(bpk_code_limit << 1);
        }
    }
}

static void bpk_emit_slice_byte(unsigned char ch)
{
    if (bpk_decoded_count >= bpk_skip_count) {
        if (bpk_output_limit == 0 || (int)bpk_output_count != bpk_output_limit) {
            bpk_output[bpk_output_count++] = bpk_ror3(ch);
        } else {
            bpk_slice_finished = 1;
        }
    }
    bpk_decoded_count++;
}

void bpk_decode_slice(int size, int skip, void *destination, const void *packed)
{
    unsigned char stack[4096];

    bpk_input = (const unsigned char *)packed;
    bpk_output = (unsigned char *)destination;
    bpk_skip_count = skip;
    bpk_output_limit = size;
    bpk_bit_offset = 0;
    bpk_stack_depth = 0;
    bpk_output_count = 0;
    bpk_decoded_count = 0;
    bpk_slice_finished = 0;
    bpk_code_width = 9;
    bpk_code_limit = 0x200;
    bpk_next_code = 0x102;

    for (;;) {
        unsigned short code = bpk_read_code_c();

        if (code == 0x100 || bpk_slice_finished != 0) {
            break;
        }
        if (code == 0x101) {
            bpk_code_width = 9;
            bpk_code_limit = 0x200;
            bpk_next_code = 0x102;
            code = bpk_read_code_c();
            bpk_walk_code = code;
            bpk_previous_code = code;
            bpk_first_character = (unsigned char)code;
            bpk_previous_character = (unsigned char)code;
            bpk_emit_slice_byte((unsigned char)code);
            continue;
        }

        bpk_walk_code = code;
        bpk_input_code = code;
        if ((short)code >= (short)bpk_next_code) {
            bpk_walk_code = bpk_previous_code;
            stack[bpk_stack_depth++] = bpk_previous_character;
        }
        while ((short)bpk_walk_code > 0xff) {
            stack[bpk_stack_depth++] = bpk_dictionary[bpk_walk_code].suffix;
            bpk_walk_code = bpk_dictionary[bpk_walk_code].prefix;
        }
        bpk_previous_character = (unsigned char)bpk_walk_code;
        bpk_first_character = (unsigned char)bpk_walk_code;
        stack[bpk_stack_depth++] = bpk_first_character;

        while (bpk_stack_depth > 0) {
            unsigned char ch = stack[--bpk_stack_depth];
            bpk_emit_slice_byte(ch);
        }

        bpk_dictionary[bpk_next_code].prefix = bpk_previous_code;
        bpk_dictionary[bpk_next_code].suffix = bpk_first_character;
        bpk_next_code++;
        bpk_previous_code = bpk_input_code;

        if ((short)bpk_next_code >= (short)bpk_code_limit && bpk_code_width != 12) {
            bpk_code_width++;
            bpk_code_limit = (unsigned short)(bpk_code_limit << 1);
        }
    }
}

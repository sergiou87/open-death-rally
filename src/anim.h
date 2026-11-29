#ifndef ANIM_H
#define ANIM_H

extern unsigned char *animation_input;
extern int animation_input_offset;
extern int animation_block_remaining;
extern int animation_bits_remaining;
extern unsigned char animation_block[];
extern unsigned char *animation_next_byte;
extern unsigned char animation_current_byte;
extern int animation_code_width;

int read_animation_code(void);
extern unsigned char animation_palette[768];
extern unsigned char *animation_output;
extern int animation_output_offset;
extern unsigned char *animation_stack;
extern unsigned char *animation_suffix;
extern int *animation_prefix;
extern int animation_code_limit;
extern int animation_clear_code;
extern int animation_end_code;
extern int animation_first_code;
extern int animation_next_code;
void decode_animation_frame(void);

#endif

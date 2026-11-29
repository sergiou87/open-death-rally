#include <stdio.h>
#include <string.h>

#include "drally.h"
#include "profile.h"
#include "rotbyte.h"

void read_saved_game_label(unsigned char *label, const char *filename)
{
    FILE *stream;
    int index, key;

    saved_game_buffer = allocate_memory(2179);
    memset(saved_game_buffer, 0, 2179);
    stream = fopen(filename, "rb");
    fread(saved_game_buffer, 2179, 1, stream);
    fclose(stream);
    key = saved_game_buffer[0];
    for (index = 1; index < 2179; ++index) {
        rotate_byte_left(saved_game_buffer + index, index % 6);
        saved_game_buffer[index] -= (unsigned char)(index * 17);
        saved_game_buffer[index] += key;
    }
    for (index = 0; index < 15; ++index)
        label[index] = saved_game_buffer[index + 4];
}

#include <stdio.h>
#include <string.h>

#include "drally.h"
#include "bpa.h"
#include "rotbyte.h"

int bpa_entry_size(const char *archive, const char *entry)
{
    char error_message[80];
    char encoded_name[16];
    int count;
    int offset;
    int found;
    int index;
    FILE *stream;
    int length;

    strcpy(encoded_name, entry);
    stream = fopen(archive, "rb");
    fread(&count, 4, 1, stream);
    fread(bpa_directory, sizeof(bpa_directory), 1, stream);
    fclose(stream);

    index = 0;
    strupr(encoded_name);
    for (; index < strlen(encoded_name); ++index) {
        encoded_name[index] += 0x75 - 3 * index;
    }

    found = -1;
    for (index = 0; index < count; ++index) {
        if (strcmp(bpa_directory[index].name, encoded_name) == 0) {
            found = index;
        }
        if (found != -1) {
            break;
        }
    }

    if (found == -1) {
        strcpy(error_message, "Problems with [");
        strcat(error_message, archive);
        strcat(error_message, "] ");
        strcat(error_message, entry);
        strcat(error_message, " file!");
        fatal_error(error_message);
    }

    stream = fopen(archive, "rb");
    fseek(stream, 4 + sizeof(bpa_directory), SEEK_SET);
    offset = 0;
    for (index = 0; index < found; ++index) {
        offset += bpa_directory[index].size;
    }
    fseek(stream, offset, SEEK_CUR);
    length = bpa_directory[found].size;
    fclose(stream);
    return length;
}

int music_entry_size(const char *entry)
{
    return bpa_entry_size("MUSICS.BPA", entry);
}

void *load_music_entry(const char *entry, unsigned char flags)
{
    unsigned size;
    unsigned char *data;
    int i;

    size = bpa_entry_size("MUSICS.BPA", entry);
    data = heap_allocate(size, flags);
    bpa_read("MUSICS.BPA", data, entry);
    for (i = 0; i < size; ++i) {
        rotate_byte_left(&data[i], i % 7);
        data[i] += 0x93;
        data[i] -= (unsigned char)(0x11 * i);
    }
    return data;
}

void decode_music_buffer(int length, unsigned char *data)
{
    int i;

    for (i = 0; i < length; ++i) {
        rotate_byte_left(&data[i], i % 7);
        data[i] += 0x93;
        data[i] -= (unsigned char)(0x11 * i);
    }
}

void load_music_bpa_entry(const char *entry_name, void *destination)
{
    int size = bpa_entry_size("MUSICS.BPA", entry_name);
    bpa_read("MUSICS.BPA", destination, entry_name);
    decode_music_buffer(size, destination);
}

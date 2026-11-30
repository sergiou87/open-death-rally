#include <string.h>

#include "race.h"
#include "drally.h"

static void copy_small_glyph(unsigned char *destination, const unsigned char *source,
                             unsigned width, unsigned height)
{
    unsigned char rows = (unsigned char)height;
    do {
        unsigned char cols = (unsigned char)width;
        do {
            unsigned char pixel = *source++;
            if (pixel != 0)
                *destination = pixel;
            destination++;
        } while (--cols != 0);
        destination = destination + 204 - width;
    } while (--rows != 0);
}

void draw_overlay_text(int x, int y, const char *text)
{
    int advance;
    int column_offset;
    const char *current;
    int index = 0;
    int row_offset;
    const unsigned char *source;
    unsigned char *destination;

    row_offset = y * 1632;
    column_offset = x * 6;
    advance = 0;
    current = text;

    for (; index < strlen(text); ++index) {
        destination = message_overlay_buffer + 1230 + advance + row_offset + column_offset;
        source = &small_font_graphics[36 * (*current - 32)];
        copy_small_glyph(destination, source, 6, 6);
        ++current;
        advance += 6;
    }
}

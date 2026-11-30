#include <string.h>

#include "race.h"
#include "drally.h"
#include "glyphs.h"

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

void draw_overlay_text_px(int px, int y, const char *text)
{
    int advance = 0;
    int row_offset = y * 1632;
    const char *current = text;
    size_t index = 0;
    size_t len = strlen(text);

    for (; index < len; ++index, ++current) {
        unsigned char ch = (unsigned char)*current;
        if (ch >= GLYPH_TOKEN_BASE && ch <= GLYPH_TOKEN_MAX) {
            int gw = draw_race_glyph(message_overlay_buffer, 204, 76,
                                     6 + px + advance, 6 + y * 8 - 1,
                                     track_palette,
                                     (InputAction)(ch - GLYPH_TOKEN_BASE));
            advance += gw + 1;
        } else {
            unsigned char *destination =
                message_overlay_buffer + 1230 + advance + row_offset + px;
            const unsigned char *source = &small_font_graphics[36 * (ch - 32)];
            copy_small_glyph(destination, source, 6, 6);
            advance += 6;
        }
    }
}

void draw_overlay_text(int x, int y, const char *text)
{
    draw_overlay_text_px(x * 6, y, text);
}

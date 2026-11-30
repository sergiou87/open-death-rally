#include <string.h>
#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "glyphs.h"

void draw_price_text(const char *text, int offset)
{
    int index = 0;
    int width = numeric_font_metrics.width;
    int height = numeric_font_metrics.height;
    int glyph_size = width * height;
    const char *current = text;
    const unsigned char *source;
    unsigned char *destination;
    for (; index < strlen(text); ++current, ++index) {
        if (*current == '$') {
            copy_menu_frame_words(menu_screen_buffer + offset, small_font_shop, width, height);
            offset += numeric_font_metrics.advances[0];
        } else {
            destination = menu_screen_buffer + offset;
            source = small_font_shop + ((unsigned char)*current - '/') * glyph_size;
            copy_menu_frame_words(destination, source, width, height);
            offset += numeric_font_metrics.advances[(unsigned char)*current - '/'];
        }
    }
}

void draw_menu_text(const char *text, int offset)
{
    int width = (unsigned char)notice_font_widths[0];
    int index = 0;
    int height = (unsigned char)notice_font_widths[1];
    int style = 0;
    int glyph_size = width * height;
    const char *current = text;
    const unsigned char *source;
    unsigned char *destination;
    unsigned char b0;
    unsigned d0;
    unsigned char b1;
    unsigned char b2;
    unsigned char b3;
    unsigned d1;
    unsigned char b4;
    unsigned short s0;
    unsigned d2;
    unsigned d3;
    unsigned d4;
    unsigned short s1;
    unsigned char b5;
    unsigned d5;
    unsigned char b6;
    unsigned d6;
    unsigned char b7;
    unsigned char b8;
    unsigned char b9;
    unsigned d7;
    unsigned short s2;
    unsigned char b10;
    unsigned char b11;
    unsigned short s3;
    unsigned short s4;
    unsigned short s5;
    unsigned char b12;
    unsigned d8;
    unsigned char b13;
    unsigned d9;
    unsigned short s6;
    unsigned short s7;
    unsigned d10;
    unsigned short s8;
    unsigned short s9;
    unsigned d11;
    unsigned d12;
    unsigned char b14;
    unsigned d13;
    unsigned char b15;
    unsigned short s10;
    unsigned short s11;
    unsigned d14;
    unsigned char b16;
    unsigned short s12;
    unsigned short s13;
    for (; index < strlen(text); ++index, ++current) {
        switch (*current) {
        case '{':
            style = 0;
            break;
        case '}':
            style = 1;
            break;
        case '[':
            style = 2;
            break;
        default:
            if ((unsigned char)*current >= GLYPH_TOKEN_BASE &&
                (unsigned char)*current <= GLYPH_TOKEN_MAX) {
                offset += draw_input_glyph_inline(
                    offset % 640, offset / 640,
                    (InputAction)((unsigned char)*current - GLYPH_TOKEN_BASE));
                break;
            }
            if (style == 0) {
                destination = menu_screen_buffer + offset;
                source = small_font_yellow + ((unsigned char)*current - 32) * glyph_size;
                copy_menu_frame_pixels(destination, source, width, height);
            }
            if (style == 1) {
                destination = menu_screen_buffer + offset;
                source = small_font_gray + ((unsigned char)*current - 32) * glyph_size;
                copy_menu_frame_pixels(destination, source, width, height);
            }
            if (style == 2) {
                destination = menu_screen_buffer + offset;
                source = small_font_white + ((unsigned char)*current - 32) * glyph_size;
                copy_menu_frame_pixels(destination, source, width, height);
            }
            offset += (unsigned char)notice_font_widths[(unsigned char)*current - 30];
            break;
        }
    }

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    
}

void draw_menu_box(int x, int y, int width, int height, int style)
{
    volatile int h40;
    int color;
    int i;
    int b4, w4, d4, y2, lim, t2;
    unsigned char *dst;
    for (i = 0; i < height - 8; ++i)
        memset(menu_screen_buffer + (y + i + 2) * 640 + x + 2, 196, width - 6);
    if (style == 0) {
        dst = menu_screen_buffer + (y * 640) + x;
        copy_menu_frame_pixels(dst, box_corners_dark, 32, 20);
        dst = ((menu_screen_buffer + (y * 640)) + x) + width - 32;
        copy_menu_frame_pixels(dst, box_corners_dark + 640, 32, 20);
        copy_menu_frame_pixels(menu_screen_buffer + ((y + height - 20) * 640) + x, box_corners_dark + 1280, 32, 20);
        b4 = (y + height - 20) * 640;
        w4 = width;
        dst = menu_screen_buffer;
        d4 = 32;
        dst = dst + b4;
        copy_menu_frame_pixels((dst + x + w4) - 32, box_corners_dark + 1920, d4, 20);
    } else {
        copy_menu_frame_pixels((menu_screen_buffer + (y * 640)) + x, box_corners_light, 32, 20);
        dst = (menu_screen_buffer + (y * 640) + x) + width - 32;
        copy_menu_frame_pixels(dst, box_corners_light + 640, 32, 20);
        copy_menu_frame_pixels(menu_screen_buffer + ((y + height - 20) * 640) + x, box_corners_light + 1280, 32, 20);
        b4 = (y + height - 20) * 640;
        w4 = width;
        dst = menu_screen_buffer;
        d4 = 32;
        dst = dst + b4;
        copy_menu_frame_pixels((dst + x + w4) - 32, box_corners_light + 1920, d4, 20);
    }
    if (style == 0)
        color = 4;
    else
        color = 7;
    y2 = y + 1;
    for (i = 0; i < width - 64; ++i)
        *(menu_screen_buffer + y2 * 640 + x + i + 32) = color;
    y2 = y + height - 7;
    lim = width;
    t2 = y2 * 4;
    lim = lim - 64;
    t2 = (t2 + y2) << 7;
    for (i = 0; i < lim; ++i)
        *(menu_screen_buffer + t2 + x + i + 32) = color;
    w4 = height - 40;
    b4 = y;
    h40 = w4;
    y2 = b4 * 4;
    d4 = h40;
    w4 = w4 << 2;
    y2 = y2 + b4;
    w4 = w4 + d4;
    y2 = y2 << 7;
    w4 = w4 << 7;
    lim = y2 + 12800;
    w4 = w4 + 12800;
    y2 = y2 + w4;
    i = lim;
    if (lim < y2) {
        do {
            *(menu_screen_buffer + i + x + 1) = color;
            i += 640;
        } while (i < y2);
    }
    w4 = height;
    b4 = y;
    w4 = w4 - 40;
    y2 = b4 * 4;
    h40 = w4;
    y2 = y2 + b4;
    b4 = h40;
    w4 = w4 << 2;
    w4 = w4 + b4;
    y2 = y2 << 7;
    w4 = w4 << 7;
    lim = y2 + 12800;
    w4 = w4 + 12800;
    y2 = y2 + w4;
    i = lim;
    if (lim < y2) {
        w4 = width;
        do {
            *((menu_screen_buffer + i + x + w4) - 5) = color;
            i += 640;
        } while (i < y2);
    }
}

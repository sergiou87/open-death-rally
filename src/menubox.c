#include <string.h>
#include "assets.h"
#include "blit.h"
#include "drally.h"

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

unsigned char gen_u1(void);
#pragma aux gen_u1 = "" value [cl] modify exact [cl];
void use_u1(unsigned char x);
#pragma aux use_u1 = "" parm nomemory [cl] modify exact [cl];
unsigned short gen_u2(void);
#pragma aux gen_u2 = "" value [cx] modify exact [cx];
void use_u2(unsigned short x);
#pragma aux use_u2 = "" parm nomemory [cx] modify exact [cx];
unsigned gen_u4(void);
#pragma aux gen_u4 = "" value [ecx] modify exact [ecx];
void use_u4(unsigned x);
#pragma aux use_u4 = "" parm nomemory [ecx] modify exact [ecx];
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
    b0 = gen_u1(); use_u1(b0);
    d0 = gen_u4(); use_u4(d0);
    b1 = gen_u1(); use_u1(b1);
    b2 = gen_u1(); use_u1(b2);
    b3 = gen_u1(); use_u1(b3);
    d1 = gen_u4(); use_u4(d1);
    b4 = gen_u1(); use_u1(b4);
    s0 = gen_u2(); use_u2(s0);
    d2 = gen_u4(); use_u4(d2);
    d3 = gen_u4(); use_u4(d3);
    d4 = gen_u4(); use_u4(d4);
    s1 = gen_u2(); use_u2(s1);
    b5 = gen_u1(); use_u1(b5);
    d5 = gen_u4(); use_u4(d5);
    b6 = gen_u1(); use_u1(b6);
    d6 = gen_u4(); use_u4(d6);
    b7 = gen_u1(); use_u1(b7);
    b8 = gen_u1(); use_u1(b8);
    b9 = gen_u1(); use_u1(b9);
    d7 = gen_u4(); use_u4(d7);
    s2 = gen_u2(); use_u2(s2);
    b10 = gen_u1(); use_u1(b10);
    b11 = gen_u1(); use_u1(b11);
    s3 = gen_u2(); use_u2(s3);
    s4 = gen_u2(); use_u2(s4);
    s5 = gen_u2(); use_u2(s5);
    b12 = gen_u1(); use_u1(b12);
    d8 = gen_u4(); use_u4(d8);
    b13 = gen_u1(); use_u1(b13);
    d9 = gen_u4(); use_u4(d9);
    s6 = gen_u2(); use_u2(s6);
    s7 = gen_u2(); use_u2(s7);
    d10 = gen_u4(); use_u4(d10);
    s8 = gen_u2(); use_u2(s8);
    s9 = gen_u2(); use_u2(s9);
    d11 = gen_u4(); use_u4(d11);
    d12 = gen_u4(); use_u4(d12);
    b14 = gen_u1(); use_u1(b14);
    d13 = gen_u4(); use_u4(d13);
    b15 = gen_u1(); use_u1(b15);
    s10 = gen_u2(); use_u2(s10);
    s11 = gen_u2(); use_u2(s11);
    d14 = gen_u4(); use_u4(d14);
    b16 = gen_u1(); use_u1(b16);
    s12 = gen_u2(); use_u2(s12);
    s13 = gen_u2(); use_u2(s13);
}

int to_eax(int v);
#pragma aux to_eax = "" parm nomemory [eax] value [eax] modify nomemory exact [eax];
int to_ebx0(int v);
#pragma aux to_ebx0 = "" parm nomemory [ebx] value [ebx] modify nomemory exact [];
int to_ebx_d(int v);
#pragma aux to_ebx_d = "" parm nomemory [ebx] value [ebx] modify nomemory exact [edx];
int to_ecx0(int v);
#pragma aux to_ecx0 = "" parm nomemory [ecx] value [ecx] modify nomemory exact [];
int to_edx(int v);
#pragma aux to_edx = "" parm nomemory [edx] value [edx] modify nomemory exact [edx];
int to_edx0(int v);
#pragma aux to_edx0 = "" parm nomemory [edx] value [edx] modify nomemory exact [];
int to_esi(int v);
#pragma aux to_esi = "" parm nomemory [esi] value [esi] modify nomemory exact [esi];
int to_esi0(int v);
#pragma aux to_esi0 = "" parm nomemory [esi] value [esi] modify nomemory exact [];
int to_esi_after_edi(int s, int t);
#pragma aux to_esi_after_edi = "" parm nomemory [esi] [edi] value [esi] modify nomemory exact [];
int to_edi(int v);
#pragma aux to_edi = "" parm nomemory [edi] value [edi] modify nomemory exact [edi];
int to_edi0(int v);
#pragma aux to_edi0 = "" parm nomemory [edi] value [edi] modify nomemory exact [];
unsigned char *p_eax(unsigned char *v);
#pragma aux p_eax = "" parm nomemory [eax] value [eax] modify nomemory exact [eax];
unsigned char *p_eax0(unsigned char *v);
#pragma aux p_eax0 = "" parm nomemory [eax] value [eax] modify nomemory exact [];
unsigned char *p_ebx(unsigned char *v);
#pragma aux p_ebx = "" parm nomemory [ebx] value [ebx] modify nomemory exact [ebx];
unsigned char *p_ebx0(unsigned char *v);
#pragma aux p_ebx0 = "" parm nomemory [ebx] value [ebx] modify nomemory exact [];
unsigned char *p_ecx(unsigned char *v);
#pragma aux p_ecx = "" parm nomemory [ecx] value [ecx] modify nomemory exact [ecx];
unsigned char *p_esi(unsigned char *v);
#pragma aux p_esi = "" parm nomemory [esi] value [esi] modify nomemory exact [esi];
int gen_eax(void);
#pragma aux gen_eax = "" parm nomemory [] value [eax] modify exact [eax];
void sink_eax(int v);
#pragma aux sink_eax = "" parm nomemory [eax] modify exact [eax];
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
        dst = p_ebx(menu_screen_buffer) + to_esi(y * 640) + x;
        copy_menu_frame_pixels(dst, box_corners_dark, 32, 20);
        dst = p_ebx0(p_eax(menu_screen_buffer + to_edi0(y * 640)) + x) + to_eax(width) - 32;
        copy_menu_frame_pixels(dst, box_corners_dark + 640, 32, 20);
        copy_menu_frame_pixels(p_eax(menu_screen_buffer) + to_edx((y + height - 20) * 640) + x, p_esi(box_corners_dark) + 1280, 32, 20);
        b4 = to_ebx0((y + height - 20) * 640);
        w4 = to_ecx0(width);
        dst = p_eax0(menu_screen_buffer);
        d4 = to_edx0(32);
        dst = p_eax(dst + b4);
        copy_menu_frame_pixels(p_eax(dst + x + w4) - 32, p_esi(box_corners_dark + 1920), d4, 20);
    } else {
        copy_menu_frame_pixels(p_eax0(p_eax0(menu_screen_buffer) + to_ecx0(y * 640)) + x, box_corners_light, 32, 20);
        dst = p_ebx(p_eax(menu_screen_buffer) + to_esi(y * 640) + x) + to_edi(width) - 32;
        copy_menu_frame_pixels(dst, box_corners_light + 640, 32, 20);
        copy_menu_frame_pixels(p_eax(menu_screen_buffer) + to_edx((y + height - 20) * 640) + x, p_esi(box_corners_light) + 1280, 32, 20);
        b4 = to_ebx0((y + height - 20) * 640);
        w4 = to_ecx0(width);
        dst = p_eax0(menu_screen_buffer);
        d4 = to_edx0(32);
        dst = p_eax(dst + b4);
        copy_menu_frame_pixels(p_eax(dst + x + w4) - 32, p_esi(box_corners_light + 1920), d4, 20);
    }
    if (style == 0)
        color = 4;
    else
        color = 7;
    y2 = to_ecx0(y + 1);
    for (i = 0; i < width - 64; ++i)
        *(menu_screen_buffer + y2 * 640 + x + i + 32) = color;
    y2 = to_ebx_d(y + height - 7);
    lim = to_esi0(width);
    t2 = to_edi0(y2 * 4);
    lim = to_esi0(to_esi_after_edi(lim, t2) - 64);
    t2 = to_edi((t2 + y2) << 7);
    for (i = 0; i < lim; ++i)
        *(menu_screen_buffer + t2 + x + i + 32) = color;
    w4 = to_ecx0(to_ecx0(height) - 40);
    b4 = to_ebx0(y);
    h40 = w4;
    y2 = to_esi0(b4 * 4);
    d4 = to_edi0(h40);
    w4 = to_ecx0(w4 << 2);
    y2 = to_esi0(y2 + b4);
    w4 = to_ecx0(w4 + d4);
    y2 = to_esi0(y2 << 7);
    w4 = to_ecx0(w4 << 7);
    lim = to_ebx0(y2 + 12800);
    w4 = to_ecx0(w4 + 12800);
    y2 = to_esi0(y2 + w4);
    i = to_edx0(lim);
    if (lim < y2) {
        do {
            *(menu_screen_buffer + i + x + 1) = color;
            i += 640;
        } while (i < y2);
    }
    w4 = to_ecx0(height);
    b4 = to_ebx0(y);
    w4 = to_ecx0(w4 - 40);
    y2 = to_esi0(b4 * 4);
    h40 = w4;
    y2 = to_esi0(y2 + b4);
    b4 = to_ebx0(h40);
    w4 = to_ecx0(w4 << 2);
    w4 = to_ecx0(w4 + b4);
    y2 = to_esi0(y2 << 7);
    w4 = to_ecx0(w4 << 7);
    lim = to_edi0(y2 + 12800);
    w4 = to_ecx0(w4 + 12800);
    y2 = to_esi0(y2 + w4);
    i = to_edx0(lim);
    if (lim < y2) {
        w4 = to_edi0(width);
        do {
            *(p_ecx(menu_screen_buffer + i + x + w4) - 5) = color;
            i += 640;
        } while (i < y2);
    }
    sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax());
}

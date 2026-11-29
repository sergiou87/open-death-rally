#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "x86_harness.h"
#include "../src/raceblit.h"

unsigned char *race_frame_buffer = NULL;
unsigned char *race_car_graphics = NULL;
unsigned char *burn_graphics = NULL;
unsigned char *track_scene_textures = NULL;

static uint64_t rng_state = 0x55AA55AA13579BDFULL;
static uint8_t next_u8(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (uint8_t)rng_state;
}

static void fill_pattern(uint8_t *buf, size_t n) {
    for (size_t i = 0; i < n; i++) buf[i] = next_u8();
}

static void test_copy_race_glyph(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "1:\n"
        "mov ch, dl\n"
        "2:\n"
        "mov al, [esi]\n"
        "or al, al\n"
        "jz 3f\n"
        "mov [ebx], al\n"
        "3:\n"
        "inc ebx\n"
        "inc esi\n"
        "dec ch\n"
        "jnz 2b\n"
        "add ebx, 512\n"
        "sub ebx, edx\n"
        "dec cl\n"
        "jnz 1b\n", NULL);

    enum { DST_SZ = 512 * 32, SRC_SZ = 256 * 32 };
    static uint8_t dst_asm[DST_SZ], dst_c[DST_SZ], src[SRC_SZ];
    uint32_t dst_addr = X86_DATA_ADDR;
    uint32_t src_addr = X86_DATA_ADDR + DST_SZ;

    /* Exhaustive all 256 byte values in 16x16 glyph */
    fill_pattern(dst_asm, DST_SZ);
    memcpy(dst_c, dst_asm, DST_SZ);
    for (int i = 0; i < 256; i++) src[i] = (uint8_t)i;
    uc_mem_write(ctx.uc, dst_addr, dst_asm, DST_SZ);
    uc_mem_write(ctx.uc, src_addr, src, SRC_SZ);
    x86_regs_t r = {0};
    r.ebx = dst_addr + 9;
    r.esi = src_addr;
    r.edx = 16;
    r.ecx = 16;
    x86_run_inline(&ctx, &r);
    uc_mem_read(ctx.uc, dst_addr, dst_asm, DST_SZ);
    copy_race_glyph(dst_c + 9, src, 16, 16);
    if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
        fprintf(stderr, "FAIL copy_race_glyph exhaustive 0..255\n");
        exit(1);
    }

    const unsigned widths[] = { 1, 3, 6, 8, 12, 32, 100, 255 };
    const unsigned heights[] = { 1, 2, 5, 16, 24 };
    uint64_t tested = 1;
    for (size_t wi = 0; wi < sizeof(widths) / sizeof(widths[0]); wi++) {
        for (size_t hi = 0; hi < sizeof(heights) / sizeof(heights[0]); hi++) {
            unsigned w = widths[wi], h = heights[hi];
            fill_pattern(dst_asm, DST_SZ);
            memcpy(dst_c, dst_asm, DST_SZ);
            for (size_t i = 0; i < (size_t)w * h; i++)
                src[i] = (next_u8() & 3) ? next_u8() : 0;

            uc_mem_write(ctx.uc, dst_addr, dst_asm, DST_SZ);
            uc_mem_write(ctx.uc, src_addr, src, SRC_SZ);
            memset(&r, 0, sizeof(r));
            r.ebx = dst_addr + 7;
            r.esi = src_addr;
            r.edx = w;
            r.ecx = h;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, dst_addr, dst_asm, DST_SZ);
            copy_race_glyph(dst_c + 7, src, w, h);
            if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
                fprintf(stderr, "FAIL copy_race_glyph(w=%u, h=%u)\n", w, h);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS copy_race_glyph: %llu cases (incl. all 256 byte values) matched\n",
           (unsigned long long)tested);
}

static void test_clear_bright_pixels(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "test edx, edx\n"
        "jz 4f\n"
        "1:\n"
        "mov ecx, edx\n"
        "2:\n"
        "cmp byte ptr [ebx], 64\n"
        "jl 3f\n"
        "mov [ebx], al\n"
        "3:\n"
        "inc ebx\n"
        "dec ecx\n"
        "jnz 2b\n"
        "add ebx, 512\n"
        "sub ebx, edx\n"
        "dec edi\n"
        "jnz 1b\n"
        "4:\n", NULL);

    enum { DST_SZ = 512 * 24 };
    static uint8_t dst_asm[DST_SZ], dst_c[DST_SZ];
    uint64_t tested = 0;

    /* Exhaustive over all 256 initial byte values across a 256x1 strip */
    fill_pattern(dst_asm, DST_SZ);
    for (int i = 0; i < 256; i++) dst_asm[10 + i] = (uint8_t)i;
    memcpy(dst_c, dst_asm, DST_SZ);
    uc_mem_write(ctx.uc, X86_DATA_ADDR, dst_asm, DST_SZ);
    x86_regs_t r = {0};
    r.ebx = X86_DATA_ADDR + 10;
    r.edx = 256;
    r.edi = 1;
    r.eax = 0x3A;
    x86_run_inline(&ctx, &r);
    uc_mem_read(ctx.uc, X86_DATA_ADDR, dst_asm, DST_SZ);
    clear_bright_pixels(dst_c + 10, 256, 1, 0x3A);
    if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
        fprintf(stderr, "FAIL clear_bright_pixels exhaustive 0..255\n");
        exit(1);
    }
    tested++;

    const unsigned widths[] = { 0, 1, 2, 7, 16, 64, 320 };
    const unsigned heights[] = { 1, 2, 5, 16 };
    for (size_t wi = 0; wi < sizeof(widths) / sizeof(widths[0]); wi++) {
        for (size_t hi = 0; hi < sizeof(heights) / sizeof(heights[0]); hi++) {
            unsigned w = widths[wi], h = heights[hi];
            int val = (int)(next_u8());
            fill_pattern(dst_asm, DST_SZ);
            memcpy(dst_c, dst_asm, DST_SZ);
            uc_mem_write(ctx.uc, X86_DATA_ADDR, dst_asm, DST_SZ);
            memset(&r, 0, sizeof(r));
            r.ebx = X86_DATA_ADDR + 13;
            r.edx = w;
            r.edi = h;
            r.eax = (uint32_t)val;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, X86_DATA_ADDR, dst_asm, DST_SZ);
            clear_bright_pixels(dst_c + 13, w, h, val);
            if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
                fprintf(stderr, "FAIL clear_bright_pixels(w=%u, h=%u)\n", w, h);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS clear_bright_pixels: %llu cases (incl. all 256 byte values) matched\n",
           (unsigned long long)tested);
}

static void test_fill_race_rectangle(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "test edx, edx\n"
        "jz 3f\n"
        "1:\n"
        "mov ecx, edx\n"
        "2:\n"
        "mov [ebx], al\n"
        "inc ebx\n"
        "dec ecx\n"
        "jnz 2b\n"
        "add ebx, 512\n"
        "sub ebx, edx\n"
        "dec edi\n"
        "jnz 1b\n"
        "3:\n", NULL);

    enum { DST_SZ = 512 * 24 };
    static uint8_t dst_asm[DST_SZ], dst_c[DST_SZ];
    const unsigned widths[] = { 0, 1, 2, 7, 16, 64, 320, 512 };
    const unsigned heights[] = { 1, 2, 5, 16 };
    uint64_t tested = 0;

    for (size_t wi = 0; wi < sizeof(widths) / sizeof(widths[0]); wi++) {
        for (size_t hi = 0; hi < sizeof(heights) / sizeof(heights[0]); hi++) {
            unsigned w = widths[wi], h = heights[hi];
            int val = (int)(next_u8() | ((unsigned)next_u8() << 8));
            fill_pattern(dst_asm, DST_SZ);
            memcpy(dst_c, dst_asm, DST_SZ);
            uc_mem_write(ctx.uc, X86_DATA_ADDR, dst_asm, DST_SZ);
            x86_regs_t r = {0};
            r.ebx = X86_DATA_ADDR + 5;
            r.edx = w;
            r.edi = h;
            r.eax = (uint32_t)val;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, X86_DATA_ADDR, dst_asm, DST_SZ);
            fill_race_rectangle(dst_c + 5, w, h, val);
            if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
                fprintf(stderr, "FAIL fill_race_rectangle(w=%u, h=%u)\n", w, h);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS fill_race_rectangle: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

static void test_draw_race_car_sprite(void) {
    /* Place pointer globals in DATA: [DATA+0]=race_frame_buffer, [DATA+4]=race_car_graphics */
    enum { FB_SZ = 102400 + 2048, GFX_SZ = 40 * 40 * 2 };
    uint32_t fb_addr = X86_DATA_ADDR + 0x1000;
    uint32_t gfx_addr = fb_addr + FB_SZ + 0x1000;

    x86_ctx_t ctx;
    x86_init(&ctx);
    char snippet[1024];
    snprintf(snippet, sizeof(snippet),
        "shl ebx, 9\n"
        "add ebx, eax\n"
        "sub ebx, 10260\n"
        "add ebx, 96\n"
        "add ebx, dword ptr [0x%x]\n"
        "add esi, dword ptr [0x%x]\n"
        "mov edx, 40\n"
        "1:\n"
        "mov eax, dword ptr [0x%x]\n"
        "cmp ebx, eax\n"
        "jg 2f\n"
        "add esi, 40\n"
        "add ebx, 512\n"
        "jmp 4f\n"
        "2:\n"
        "mov ecx, 40\n"
        "3:\n"
        "mov al, [esi]\n"
        "test al, al\n"
        "jz 5f\n"
        "mov [ebx], al\n"
        "5:\n"
        "inc ebx\n"
        "inc esi\n"
        "dec ecx\n"
        "jnz 3b\n"
        "add ebx, 472\n"
        "4:\n"
        "mov eax, dword ptr [0x%x]\n"
        "add eax, 102400\n"
        "cmp ebx, eax\n"
        "jge 6f\n"
        "dec edx\n"
        "jnz 1b\n"
        "6:\n", X86_DATA_ADDR, X86_DATA_ADDR + 4, X86_DATA_ADDR, X86_DATA_ADDR);
    x86_asm_snippet(&ctx, snippet, NULL);

    static uint8_t fb_asm[FB_SZ], fb_c[FB_SZ], gfx[GFX_SZ];
    for (size_t i = 0; i < GFX_SZ; i++) gfx[i] = (next_u8() & 3) ? next_u8() : 0;
    uc_mem_write(ctx.uc, X86_DATA_ADDR, &fb_addr, 4);
    uc_mem_write(ctx.uc, X86_DATA_ADDR + 4, &gfx_addr, 4);
    uc_mem_write(ctx.uc, gfx_addr, gfx, GFX_SZ);
    race_frame_buffer = fb_c;
    race_car_graphics = gfx;

    /* Test top clip, exact pos==0 boundary (y=20, x=-76 -> 20*512-76-10260+96=0), mid, bottom clip */
    const int xs[] = { -77, -76, -75, -20, 0, 50, 160, 319 };
    const int ys[] = { -25, -19, 0, 19, 20, 21, 100, 180, 199, 200, 219 };
    uint64_t tested = 0;
    for (size_t xi = 0; xi < sizeof(xs) / sizeof(xs[0]); xi++) {
        for (size_t yi = 0; yi < sizeof(ys) / sizeof(ys[0]); yi++) {
            int x = xs[xi], y = ys[yi];
            int off = (int)((tested & 1) * 1600);
            fill_pattern(fb_asm, FB_SZ);
            memcpy(fb_c, fb_asm, FB_SZ);
            uc_mem_write(ctx.uc, fb_addr, fb_asm, FB_SZ);

            x86_regs_t r = {0};
            r.eax = (uint32_t)x;
            r.ebx = (uint32_t)y;
            r.esi = (uint32_t)off;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, fb_addr, fb_asm, FB_SZ);

            draw_race_car_sprite(x, y, off);
            if (memcmp(fb_asm, fb_c, FB_SZ) != 0) {
                fprintf(stderr, "FAIL draw_race_car_sprite(x=%d, y=%d, off=%d)\n", x, y, off);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS draw_race_car_sprite: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

static void test_draw_burn_sprite(void) {
    enum { FB_SZ = 102400 + 2048, GFX_SZ = 16 * 16 * 2 };
    uint32_t fb_addr = X86_DATA_ADDR + 0x1000;
    uint32_t gfx_addr = fb_addr + FB_SZ + 0x1000;

    x86_ctx_t ctx;
    x86_init(&ctx);
    char snippet[1024];
    snprintf(snippet, sizeof(snippet),
        "shl ebx, 9\n"
        "add ebx, eax\n"
        "sub ebx, 4104\n"
        "add ebx, 96\n"
        "add ebx, dword ptr [0x%x]\n"
        "add esi, dword ptr [0x%x]\n"
        "mov edx, 16\n"
        "1:\n"
        "mov eax, dword ptr [0x%x]\n"
        "cmp ebx, eax\n"
        "jg 2f\n"
        "add esi, 16\n"
        "add ebx, 512\n"
        "jmp 4f\n"
        "2:\n"
        "mov ecx, 16\n"
        "3:\n"
        "mov al, [esi]\n"
        "test al, al\n"
        "jz 5f\n"
        "mov [ebx], al\n"
        "5:\n"
        "inc ebx\n"
        "inc esi\n"
        "dec ecx\n"
        "jnz 3b\n"
        "add ebx, 496\n"
        "4:\n"
        "mov eax, dword ptr [0x%x]\n"
        "add eax, 102400\n"
        "cmp ebx, eax\n"
        "jge 6f\n"
        "dec edx\n"
        "jnz 1b\n"
        "6:\n", X86_DATA_ADDR, X86_DATA_ADDR + 4, X86_DATA_ADDR, X86_DATA_ADDR);
    x86_asm_snippet(&ctx, snippet, NULL);

    static uint8_t fb_asm[FB_SZ], fb_c[FB_SZ], gfx[GFX_SZ];
    for (size_t i = 0; i < GFX_SZ; i++) gfx[i] = (next_u8() & 3) ? next_u8() : 0;
    uc_mem_write(ctx.uc, X86_DATA_ADDR, &fb_addr, 4);
    uc_mem_write(ctx.uc, X86_DATA_ADDR + 4, &gfx_addr, 4);
    uc_mem_write(ctx.uc, gfx_addr, gfx, GFX_SZ);
    race_frame_buffer = fb_c;
    burn_graphics = gfx;

    /* pos == 0 when y=8, x=-88 -> 8*512-88-4104+96 = 0 */
    const int xs[] = { -89, -88, -87, 0, 50, 160, 319 };
    const int ys[] = { -10, 0, 7, 8, 9, 100, 190, 199, 207 };
    uint64_t tested = 0;
    for (size_t xi = 0; xi < sizeof(xs) / sizeof(xs[0]); xi++) {
        for (size_t yi = 0; yi < sizeof(ys) / sizeof(ys[0]); yi++) {
            int x = xs[xi], y = ys[yi];
            int off = (int)((tested & 1) * 256);
            fill_pattern(fb_asm, FB_SZ);
            memcpy(fb_c, fb_asm, FB_SZ);
            uc_mem_write(ctx.uc, fb_addr, fb_asm, FB_SZ);

            x86_regs_t r = {0};
            r.eax = (uint32_t)x;
            r.ebx = (uint32_t)y;
            r.esi = (uint32_t)off;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, fb_addr, fb_asm, FB_SZ);

            draw_burn_sprite(x, y, off);
            if (memcmp(fb_asm, fb_c, FB_SZ) != 0) {
                fprintf(stderr, "FAIL draw_burn_sprite(x=%d, y=%d, off=%d)\n", x, y, off);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS draw_burn_sprite: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

static void test_draw_track_decoration_sprite(void) {
    enum { FB_SZ = 102400 + 2048, TEX_SZ = 64 * 64 * 2 };
    uint32_t fb_addr = X86_DATA_ADDR + 0x1000;
    uint32_t tex_addr = fb_addr + FB_SZ + 0x1000;
    uint32_t dec_addr = tex_addr + TEX_SZ + 0x100;

    x86_ctx_t ctx;
    x86_init(&ctx);
    char snippet[1024];
    snprintf(snippet, sizeof(snippet),
        "shl ebx, 9\n"
        "add ebx, eax\n"
        "add ebx, 96\n"
        "add ebx, dword ptr [0x%x]\n"
        "mov esi, dword ptr [0x%x]\n"
        "add esi, [edi+8]\n"
        "mov edx, [edi+4]\n"
        "1:\n"
        "mov eax, dword ptr [0x%x]\n"
        "cmp ebx, eax\n"
        "jg 2f\n"
        "add esi, [edi]\n"
        "add ebx, 512\n"
        "jmp 4f\n"
        "2:\n"
        "mov ecx, [edi]\n"
        "3:\n"
        "mov al, [esi]\n"
        "test al, al\n"
        "jz 5f\n"
        "mov [ebx], al\n"
        "5:\n"
        "inc ebx\n"
        "inc esi\n"
        "dec ecx\n"
        "jnz 3b\n"
        "add ebx, 512\n"
        "sub ebx, [edi]\n"
        "4:\n"
        "mov eax, dword ptr [0x%x]\n"
        "add eax, 102400\n"
        "cmp ebx, eax\n"
        "jge 6f\n"
        "dec edx\n"
        "jnz 1b\n"
        "6:\n", X86_DATA_ADDR, X86_DATA_ADDR + 4, X86_DATA_ADDR, X86_DATA_ADDR);
    x86_asm_snippet(&ctx, snippet, NULL);

    static uint8_t fb_asm[FB_SZ], fb_c[FB_SZ], tex[TEX_SZ];
    for (size_t i = 0; i < TEX_SZ; i++) tex[i] = (next_u8() & 3) ? next_u8() : 0;
    uc_mem_write(ctx.uc, X86_DATA_ADDR, &fb_addr, 4);
    uc_mem_write(ctx.uc, X86_DATA_ADDR + 4, &tex_addr, 4);
    uc_mem_write(ctx.uc, tex_addr, tex, TEX_SZ);
    race_frame_buffer = fb_c;
    track_scene_textures = tex;

    const int32_t decs[][3] = {
        { 1, 1, 0 },
        { 16, 16, 100 },
        { 32, 48, 512 },
        { 64, 32, 1024 }
    };
    const int xs[] = { -97, -96, -95, 0, 50, 200 };
    const int ys[] = { -10, -1, 0, 1, 100, 180, 199 };
    uint64_t tested = 0;

    for (size_t di = 0; di < sizeof(decs) / sizeof(decs[0]); di++) {
        uc_mem_write(ctx.uc, dec_addr, decs[di], 12);
        for (size_t xi = 0; xi < sizeof(xs) / sizeof(xs[0]); xi++) {
            for (size_t yi = 0; yi < sizeof(ys) / sizeof(ys[0]); yi++) {
                int x = xs[xi], y = ys[yi];
                fill_pattern(fb_asm, FB_SZ);
                memcpy(fb_c, fb_asm, FB_SZ);
                uc_mem_write(ctx.uc, fb_addr, fb_asm, FB_SZ);

                x86_regs_t r = {0};
                r.eax = (uint32_t)x;
                r.ebx = (uint32_t)y;
                r.edi = dec_addr;
                x86_run_inline(&ctx, &r);
                uc_mem_read(ctx.uc, fb_addr, fb_asm, FB_SZ);

                draw_track_decoration_sprite(x, y, decs[di]);
                if (memcmp(fb_asm, fb_c, FB_SZ) != 0) {
                    fprintf(stderr, "FAIL draw_track_decoration_sprite(di=%zu, x=%d, y=%d)\n", di, x, y);
                    exit(1);
                }
                tested++;
            }
        }
    }
    x86_close(&ctx);
    printf("PASS draw_track_decoration_sprite: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

static void test_copy_particle_rows(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "mov eax, [esi]\n"
        "mov [ebx], eax\n"
        "add ebx, edx\n"
        "add esi, ecx\n"
        "mov eax, [esi]\n"
        "mov [ebx], eax\n"
        "add ebx, edx\n"
        "add esi, ecx\n"
        "mov eax, [esi]\n"
        "mov [ebx], eax\n"
        "add ebx, edx\n"
        "add esi, ecx\n"
        "mov eax, [esi]\n"
        "mov [ebx], eax\n", NULL);

    enum { BUF_SZ = 4096 };
    static uint8_t dst_asm[BUF_SZ], dst_c[BUF_SZ], src[BUF_SZ];
    const unsigned strides[] = { 4, 5, 8, 16, 64, 320, 512, 640 };
    uint64_t tested = 0;

    for (size_t di = 0; di < sizeof(strides) / sizeof(strides[0]); di++) {
        for (size_t si = 0; si < sizeof(strides) / sizeof(strides[0]); si++) {
            unsigned dstride = strides[di], sstride = strides[si];
            fill_pattern(dst_asm, BUF_SZ);
            memcpy(dst_c, dst_asm, BUF_SZ);
            fill_pattern(src, BUF_SZ);

            uint32_t dst_addr = X86_DATA_ADDR;
            uint32_t src_addr = X86_DATA_ADDR + BUF_SZ;
            uc_mem_write(ctx.uc, dst_addr, dst_asm, BUF_SZ);
            uc_mem_write(ctx.uc, src_addr, src, BUF_SZ);

            x86_regs_t r = {0};
            r.ebx = dst_addr + 3;
            r.esi = src_addr + 1;
            r.edx = dstride;
            r.ecx = sstride;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, dst_addr, dst_asm, BUF_SZ);

            copy_particle_rows(dst_c + 3, src + 1, dstride, sstride);
            if (memcmp(dst_asm, dst_c, BUF_SZ) != 0) {
                fprintf(stderr, "FAIL copy_particle_rows(ds=%u, ss=%u)\n", dstride, sstride);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS copy_particle_rows: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

int main(void) {
    test_copy_race_glyph();
    test_clear_bright_pixels();
    test_fill_race_rectangle();
    test_draw_race_car_sprite();
    test_draw_burn_sprite();
    test_draw_track_decoration_sprite();
    test_copy_particle_rows();
    return 0;
}

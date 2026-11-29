#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "x86_harness.h"

static uint64_t rng_state = 0x1122334455667788ULL;
static uint8_t next_u8(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (uint8_t)rng_state;
}

static void fill_pattern(uint8_t *buf, size_t n) {
    for (size_t i = 0; i < n; i++) buf[i] = next_u8();
}

static void copy_small_glyph_204_c(unsigned char *destination, const unsigned char *source,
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

static void test_copy_small_glyph_ovltext(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "1:\n"
        "mov ch, dl\n"
        "2:\n"
        "mov al, [esi]\n"
        "or al, al\n"
        "jz 3f\n"
        "mov [edi], al\n"
        "3:\n"
        "inc edi\n"
        "inc esi\n"
        "dec ch\n"
        "jnz 2b\n"
        "add edi, 204\n"
        "sub edi, edx\n"
        "dec cl\n"
        "jnz 1b\n", NULL);

    enum { DST_SZ = 204 * 24, SRC_SZ = 256 * 24 };
    static uint8_t dst_asm[DST_SZ], dst_c[DST_SZ], src[SRC_SZ];
    uint32_t dst_addr = X86_DATA_ADDR;
    uint32_t src_addr = X86_DATA_ADDR + DST_SZ;
    const unsigned widths[] = { 1, 5, 8, 16, 64, 200 };
    const unsigned heights[] = { 1, 2, 7, 16 };
    uint64_t tested = 0;

    for (size_t wi = 0; wi < sizeof(widths) / sizeof(widths[0]); wi++) {
        for (size_t hi = 0; hi < sizeof(heights) / sizeof(heights[0]); hi++) {
            unsigned w = widths[wi], h = heights[hi];
            fill_pattern(dst_asm, DST_SZ);
            memcpy(dst_c, dst_asm, DST_SZ);
            for (size_t i = 0; i < (size_t)w * h; i++)
                src[i] = (i < 256) ? (uint8_t)i : ((next_u8() & 3) ? next_u8() : 0);

            uc_mem_write(ctx.uc, dst_addr, dst_asm, DST_SZ);
            uc_mem_write(ctx.uc, src_addr, src, SRC_SZ);
            x86_regs_t r = {0};
            r.edi = dst_addr + 3;
            r.esi = src_addr;
            r.edx = w;
            r.ecx = h;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, dst_addr, dst_asm, DST_SZ);
            copy_small_glyph_204_c(dst_c + 3, src, w, h);
            if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
                fprintf(stderr, "FAIL copy_small_glyph(ovltext, w=%u, h=%u)\n", w, h);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS copy_small_glyph (ovltext): %llu cases matched\n", (unsigned long long)tested);
}

static void copy_small_glyph_320_c(unsigned char *destination, const unsigned char *source,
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
        destination = destination + 320 - width;
    } while (--rows != 0);
}

static void test_copy_small_glyph_racecore(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "1:\n"
        "mov ch, dl\n"
        "2:\n"
        "mov al, [esi]\n"
        "or al, al\n"
        "jz 3f\n"
        "mov [edi], al\n"
        "3:\n"
        "inc edi\n"
        "inc esi\n"
        "dec ch\n"
        "jnz 2b\n"
        "add edi, 320\n"
        "sub edi, edx\n"
        "dec cl\n"
        "jnz 1b\n", NULL);

    enum { DST_SZ = 320 * 24, SRC_SZ = 256 * 24 };
    static uint8_t dst_asm[DST_SZ], dst_c[DST_SZ], src[SRC_SZ];
    uint32_t dst_addr = X86_DATA_ADDR;
    uint32_t src_addr = X86_DATA_ADDR + DST_SZ;
    const unsigned widths[] = { 1, 5, 8, 16, 64, 255 };
    const unsigned heights[] = { 1, 2, 7, 16 };
    uint64_t tested = 0;

    for (size_t wi = 0; wi < sizeof(widths) / sizeof(widths[0]); wi++) {
        for (size_t hi = 0; hi < sizeof(heights) / sizeof(heights[0]); hi++) {
            unsigned w = widths[wi], h = heights[hi];
            fill_pattern(dst_asm, DST_SZ);
            memcpy(dst_c, dst_asm, DST_SZ);
            for (size_t i = 0; i < (size_t)w * h; i++)
                src[i] = (i < 256) ? (uint8_t)i : ((next_u8() & 3) ? next_u8() : 0);

            uc_mem_write(ctx.uc, dst_addr, dst_asm, DST_SZ);
            uc_mem_write(ctx.uc, src_addr, src, SRC_SZ);
            x86_regs_t r = {0};
            r.edi = dst_addr + 5;
            r.esi = src_addr;
            r.edx = w;
            r.ecx = h;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, dst_addr, dst_asm, DST_SZ);
            copy_small_glyph_320_c(dst_c + 5, src, w, h);
            if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
                fprintf(stderr, "FAIL copy_small_glyph(racecore, w=%u, h=%u)\n", w, h);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS copy_small_glyph (racecore): %llu cases matched\n", (unsigned long long)tested);
}

static int g_mask_width, g_hit_cx, g_hit_cy;

static int check_car_wall_mask_c(unsigned char *mask_ptr, unsigned char *spr_ptr)
{
    int row, col;
    for (row = 0; row < 40; row++) {
        for (col = 0; col < 40; col++) {
            if ((signed char)*spr_ptr > 3) {
                unsigned char v = *mask_ptr & 15;
                if (v < 4) {
                    g_hit_cx = col;
                    g_hit_cy = row;
                    return (int)v;
                }
            }
            mask_ptr++;
            spr_ptr++;
        }
        mask_ptr += g_mask_width - 40;
    }
    return 15;
}

static void test_check_car_wall_mask(void) {
    /* Globals in DATA: +0=mask_width, +4=race_hit_cx, +8=race_hit_cy */
    uint32_t mw_addr = X86_DATA_ADDR;
    uint32_t cx_addr = X86_DATA_ADDR + 4;
    uint32_t cy_addr = X86_DATA_ADDR + 8;
    uint32_t mask_addr = X86_DATA_ADDR + 0x1000;
    uint32_t spr_addr  = X86_DATA_ADDR + 0x20000;

    x86_ctx_t ctx;
    x86_init(&ctx);
    char snippet[1024];
    snprintf(snippet, sizeof(snippet),
        "mov esi, 15\n"
        "xor edx, edx\n"
        "xor eax, eax\n"
        "1:\n"
        "xor ecx, ecx\n"
        "2:\n"
        "cmp byte ptr [ebx], 3\n"
        "jle 3f\n"
        "mov al, [edi]\n"
        "and al, 15\n"
        "cmp al, 4\n"
        "jge 3f\n"
        "mov esi, eax\n"
        "mov dword ptr [0x%x], ecx\n"
        "mov dword ptr [0x%x], edx\n"
        "jmp 4f\n"
        "3:\n"
        "inc edi\n"
        "inc ebx\n"
        "inc ecx\n"
        "cmp ecx, 40\n"
        "jnz 2b\n"
        "add edi, dword ptr [0x%x]\n"
        "sub edi, 40\n"
        "inc edx\n"
        "cmp edx, 40\n"
        "jnz 1b\n"
        "4:\n", cx_addr, cy_addr, mw_addr);
    x86_asm_snippet(&ctx, snippet, NULL);

    static uint8_t mask[512 * 40], spr[40 * 40];
    uint64_t tested = 0;

    /* Exhaustive over all 256 sprite byte values and all 256 mask byte values at (0,0) */
    g_mask_width = 128;
    int32_t mw = g_mask_width;
    uc_mem_write(ctx.uc, mw_addr, &mw, 4);
    memset(mask, 0x0F, sizeof(mask));
    memset(spr, 0, sizeof(spr));
    for (int sv = 0; sv < 256; sv++) {
        for (int mv = 0; mv < 16; mv++) {
            spr[0] = (uint8_t)sv;
            mask[0] = (uint8_t)(mv | ((sv & 0xF) << 4));
            int32_t init_cx = -1, init_cy = -1;
            uc_mem_write(ctx.uc, cx_addr, &init_cx, 4);
            uc_mem_write(ctx.uc, cy_addr, &init_cy, 4);
            uc_mem_write(ctx.uc, mask_addr, mask, 40);
            uc_mem_write(ctx.uc, spr_addr, spr, 40 * 40);

            x86_regs_t r = {0};
            r.edi = mask_addr;
            r.ebx = spr_addr;
            x86_run_inline(&ctx, &r);
            int32_t asm_cx, asm_cy;
            uc_mem_read(ctx.uc, cx_addr, &asm_cx, 4);
            uc_mem_read(ctx.uc, cy_addr, &asm_cy, 4);

            g_hit_cx = -1;
            g_hit_cy = -1;
            int c_ret = check_car_wall_mask_c(mask, spr);
            if ((int)r.esi != c_ret || asm_cx != g_hit_cx || asm_cy != g_hit_cy) {
                fprintf(stderr, "FAIL check_car_wall_mask(sv=%d, mv=%d): asm=(%d,%d,%d) c=(%d,%d,%d)\n",
                        sv, mv, (int)r.esi, asm_cx, asm_cy, c_ret, g_hit_cx, g_hit_cy);
                exit(1);
            }
            tested++;
        }
    }

    /* Random full 40x40 boards across several mask_widths */
    const int mws[] = { 40, 64, 256, 512 };
    for (size_t mi = 0; mi < sizeof(mws) / sizeof(mws[0]); mi++) {
        g_mask_width = mws[mi];
        mw = g_mask_width;
        uc_mem_write(ctx.uc, mw_addr, &mw, 4);
        for (int t = 0; t < 25; t++) {
            for (size_t i = 0; i < (size_t)g_mask_width * 40; i++)
                mask[i] = (next_u8() % 20 == 0) ? (next_u8() & 3) : (4 + (next_u8() % 12));
            for (size_t i = 0; i < 1600; i++)
                spr[i] = (next_u8() % 10 == 0) ? next_u8() : (next_u8() & 3);

            int32_t init_cx = -99, init_cy = -99;
            uc_mem_write(ctx.uc, cx_addr, &init_cx, 4);
            uc_mem_write(ctx.uc, cy_addr, &init_cy, 4);
            uc_mem_write(ctx.uc, mask_addr, mask, (size_t)g_mask_width * 40);
            uc_mem_write(ctx.uc, spr_addr, spr, 1600);

            x86_regs_t r = {0};
            r.edi = mask_addr;
            r.ebx = spr_addr;
            x86_run_inline(&ctx, &r);
            int32_t asm_cx, asm_cy;
            uc_mem_read(ctx.uc, cx_addr, &asm_cx, 4);
            uc_mem_read(ctx.uc, cy_addr, &asm_cy, 4);

            g_hit_cx = -99;
            g_hit_cy = -99;
            int c_ret = check_car_wall_mask_c(mask, spr);
            if ((int)r.esi != c_ret || asm_cx != g_hit_cx || asm_cy != g_hit_cy) {
                fprintf(stderr, "FAIL check_car_wall_mask random mw=%d t=%d\n", g_mask_width, t);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS check_car_wall_mask: %llu cases (incl. exhaustive 256x16 byte matrix) matched\n",
           (unsigned long long)tested);
}

static void blit_obstacle_16_c(unsigned char *dst, const unsigned char *src, unsigned rows)
{
    unsigned char r = (unsigned char)rows;
    do {
        int col;
        for (col = 0; col < 16; col++) {
            unsigned char pixel = *src++;
            if (pixel != 0)
                *dst = pixel;
            dst++;
        }
        dst += 496;
    } while (--r != 0);
}

static void test_blit_obstacle_16(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "1:\n"
        "mov ch, 16\n"
        "2:\n"
        "mov al, [ebx]\n"
        "or al, al\n"
        "jz 3f\n"
        "mov [edi], al\n"
        "3:\n"
        "inc ebx\n"
        "inc edi\n"
        "dec ch\n"
        "jnz 2b\n"
        "add edi, 496\n"
        "dec cl\n"
        "jnz 1b\n", NULL);

    enum { DST_SZ = 512 * 24, SRC_SZ = 16 * 24 };
    static uint8_t dst_asm[DST_SZ], dst_c[DST_SZ], src[SRC_SZ];
    uint32_t dst_addr = X86_DATA_ADDR;
    uint32_t src_addr = X86_DATA_ADDR + DST_SZ;
    uint64_t tested = 0;

    for (unsigned rows = 1; rows <= 16; rows++) {
        fill_pattern(dst_asm, DST_SZ);
        memcpy(dst_c, dst_asm, DST_SZ);
        for (size_t i = 0; i < 256; i++) src[i] = (uint8_t)i;
        uc_mem_write(ctx.uc, dst_addr, dst_asm, DST_SZ);
        uc_mem_write(ctx.uc, src_addr, src, SRC_SZ);
        x86_regs_t r = {0};
        r.edi = dst_addr + 9;
        r.ebx = src_addr;
        r.ecx = rows;
        x86_run_inline(&ctx, &r);
        uc_mem_read(ctx.uc, dst_addr, dst_asm, DST_SZ);
        blit_obstacle_16_c(dst_c + 9, src, rows);
        if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
            fprintf(stderr, "FAIL blit_obstacle_16(rows=%u)\n", rows);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS blit_obstacle_16: %llu cases (rows 1..16, all 256 byte values) matched\n",
           (unsigned long long)tested);
}

static void copy_masked_menu_tile_c(const unsigned char *mask, const unsigned char *background,
                                    unsigned char *destination, unsigned width, unsigned height)
{
    unsigned char rows = (unsigned char)height;
    do {
        unsigned char cols = (unsigned char)width;
        do {
            unsigned char m = *mask++;
            if (m != 0)
                *destination = *background;
            destination++;
            background++;
        } while (--cols != 0);
        destination = destination + 640 - width;
        background = background + 640 - width;
    } while (--rows != 0);
}

static void test_copy_masked_menu_tile(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "1:\n"
        "mov ch, dl\n"
        "2:\n"
        "mov al, [esi]\n"
        "or al, al\n"
        "jz 3f\n"
        "mov al, [edi]\n"
        "mov [ebx], al\n"
        "3:\n"
        "inc ebx\n"
        "inc esi\n"
        "inc edi\n"
        "dec ch\n"
        "jnz 2b\n"
        "add ebx, 640\n"
        "sub ebx, edx\n"
        "add edi, 640\n"
        "sub edi, edx\n"
        "dec cl\n"
        "jnz 1b\n", NULL);

    enum { BUF_SZ = 640 * 24, MASK_SZ = 256 * 24 };
    static uint8_t dst_asm[BUF_SZ], dst_c[BUF_SZ], bg[BUF_SZ], mask[MASK_SZ];
    uint32_t dst_addr  = X86_DATA_ADDR;
    uint32_t bg_addr   = dst_addr + BUF_SZ;
    uint32_t mask_addr = bg_addr + BUF_SZ;
    const unsigned widths[] = { 1, 7, 16, 64, 255 };
    const unsigned heights[] = { 1, 2, 8, 16 };
    uint64_t tested = 0;

    for (size_t wi = 0; wi < sizeof(widths) / sizeof(widths[0]); wi++) {
        for (size_t hi = 0; hi < sizeof(heights) / sizeof(heights[0]); hi++) {
            unsigned w = widths[wi], h = heights[hi];
            fill_pattern(dst_asm, BUF_SZ);
            memcpy(dst_c, dst_asm, BUF_SZ);
            fill_pattern(bg, BUF_SZ);
            for (size_t i = 0; i < (size_t)w * h; i++)
                mask[i] = (i < 256) ? (uint8_t)i : ((next_u8() & 3) ? next_u8() : 0);

            uc_mem_write(ctx.uc, dst_addr, dst_asm, BUF_SZ);
            uc_mem_write(ctx.uc, bg_addr, bg, BUF_SZ);
            uc_mem_write(ctx.uc, mask_addr, mask, MASK_SZ);

            x86_regs_t r = {0};
            r.esi = mask_addr;
            r.edi = bg_addr + 11;
            r.ebx = dst_addr + 11;
            r.edx = w;
            r.ecx = h;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, dst_addr, dst_asm, BUF_SZ);
            copy_masked_menu_tile_c(mask, bg + 11, dst_c + 11, w, h);
            if (memcmp(dst_asm, dst_c, BUF_SZ) != 0) {
                fprintf(stderr, "FAIL copy_masked_menu_tile(w=%u, h=%u)\n", w, h);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS copy_masked_menu_tile: %llu cases matched\n", (unsigned long long)tested);
}

int main(void) {
    test_copy_small_glyph_ovltext();
    test_copy_small_glyph_racecore();
    test_check_car_wall_mask();
    test_blit_obstacle_16();
    test_copy_masked_menu_tile();
    return 0;
}

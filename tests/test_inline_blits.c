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

int main(void) {
    test_copy_small_glyph_ovltext();
    test_copy_small_glyph_racecore();
    return 0;
}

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

int main(void) {
    test_copy_race_glyph();
    return 0;
}

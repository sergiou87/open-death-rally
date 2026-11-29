#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "x86_harness.h"
#include "../src/blit.h"

static uint64_t rng_state = 0xCAFEBABE12345678ULL;
static uint8_t next_u8(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (uint8_t)rng_state;
}

static void fill_pattern(uint8_t *buf, size_t n) {
    for (size_t i = 0; i < n; i++) buf[i] = next_u8();
}

static void test_copy_menu_frame_words(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "shr dl, 2\n"
        "1:\n"
        "mov ch, dl\n"
        "2:\n"
        "mov eax, [esi]\n"
        "mov [ebx], eax\n"
        "add ebx, 4\n"
        "add esi, 4\n"
        "dec ch\n"
        "jnz 2b\n"
        "add ebx, 640\n"
        "shl dl, 2\n"
        "sub ebx, edx\n"
        "shr dl, 2\n"
        "dec cl\n"
        "jnz 1b\n", NULL);

    enum { DST_SZ = 640 * 40, SRC_SZ = 256 * 40 };
    static uint8_t dst_asm[DST_SZ], dst_c[DST_SZ], src[SRC_SZ];
    const unsigned widths[] = { 4, 8, 12, 16, 20, 32, 64, 128, 252, 5, 7, 13 };
    const unsigned heights[] = { 1, 2, 3, 5, 16, 32 };
    uint64_t tested = 0;

    for (size_t wi = 0; wi < sizeof(widths) / sizeof(widths[0]); wi++) {
        for (size_t hi = 0; hi < sizeof(heights) / sizeof(heights[0]); hi++) {
            unsigned w = widths[wi], h = heights[hi];
            fill_pattern(dst_asm, DST_SZ);
            memcpy(dst_c, dst_asm, DST_SZ);
            fill_pattern(src, SRC_SZ);

            uint32_t dst_addr = X86_DATA_ADDR;
            uint32_t src_addr = X86_DATA_ADDR + DST_SZ;
            uc_mem_write(ctx.uc, dst_addr, dst_asm, DST_SZ);
            uc_mem_write(ctx.uc, src_addr, src, SRC_SZ);

            x86_regs_t r = {0};
            r.ebx = dst_addr + 17;
            r.esi = src_addr;
            r.edx = w;
            r.ecx = h;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, dst_addr, dst_asm, DST_SZ);

            copy_menu_frame_words(dst_c + 17, src, w, h);

            if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
                fprintf(stderr, "FAIL copy_menu_frame_words(w=%u, h=%u)\n", w, h);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS copy_menu_frame_words: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

static void test_copy_race_frame_words(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "shr dl, 2\n"
        "1:\n"
        "mov ch, dl\n"
        "2:\n"
        "mov eax, [esi]\n"
        "mov [ebx], eax\n"
        "add ebx, 4\n"
        "add esi, 4\n"
        "dec ch\n"
        "jnz 2b\n"
        "add ebx, 512\n"
        "shl dl, 2\n"
        "sub ebx, edx\n"
        "shr dl, 2\n"
        "dec cl\n"
        "jnz 1b\n", NULL);

    enum { DST_SZ = 512 * 40, SRC_SZ = 256 * 40 };
    static uint8_t dst_asm[DST_SZ], dst_c[DST_SZ], src[SRC_SZ];
    const unsigned widths[] = { 4, 8, 12, 16, 20, 32, 64, 128, 252, 5, 7, 13 };
    const unsigned heights[] = { 1, 2, 3, 5, 16, 32 };
    uint64_t tested = 0;

    for (size_t wi = 0; wi < sizeof(widths) / sizeof(widths[0]); wi++) {
        for (size_t hi = 0; hi < sizeof(heights) / sizeof(heights[0]); hi++) {
            unsigned w = widths[wi], h = heights[hi];
            fill_pattern(dst_asm, DST_SZ);
            memcpy(dst_c, dst_asm, DST_SZ);
            fill_pattern(src, SRC_SZ);

            uint32_t dst_addr = X86_DATA_ADDR;
            uint32_t src_addr = X86_DATA_ADDR + DST_SZ;
            uc_mem_write(ctx.uc, dst_addr, dst_asm, DST_SZ);
            uc_mem_write(ctx.uc, src_addr, src, SRC_SZ);

            x86_regs_t r = {0};
            r.ebx = dst_addr + 13;
            r.esi = src_addr;
            r.edx = w;
            r.ecx = h;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, dst_addr, dst_asm, DST_SZ);

            copy_race_frame_words(dst_c + 13, src, w, h);

            if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
                fprintf(stderr, "FAIL copy_race_frame_words(w=%u, h=%u)\n", w, h);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS copy_race_frame_words: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

static void test_copy_menu_frame_pixels(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "1:\n"
        "mov edi, edx\n"
        "2:\n"
        "mov al, [esi]\n"
        "or al, al\n"
        "jz 3f\n"
        "mov [ebx], al\n"
        "3:\n"
        "inc ebx\n"
        "inc esi\n"
        "dec edi\n"
        "jnz 2b\n"
        "add ebx, 640\n"
        "sub ebx, edx\n"
        "dec ecx\n"
        "jnz 1b\n", NULL);

    enum { DST_SZ = 640 * 24, SRC_SZ = 640 * 24 };
    static uint8_t dst_asm[DST_SZ], dst_c[DST_SZ], src[SRC_SZ];
    /* Exhaustively test all 256 byte values in a 256x1 row first */
    fill_pattern(dst_asm, DST_SZ);
    memcpy(dst_c, dst_asm, DST_SZ);
    for (int i = 0; i < 256; i++) src[i] = (uint8_t)i;
    uint32_t dst_addr = X86_DATA_ADDR;
    uint32_t src_addr = X86_DATA_ADDR + DST_SZ;
    uc_mem_write(ctx.uc, dst_addr, dst_asm, DST_SZ);
    uc_mem_write(ctx.uc, src_addr, src, SRC_SZ);
    x86_regs_t r = {0};
    r.ebx = dst_addr + 5;
    r.esi = src_addr;
    r.edx = 256;
    r.ecx = 1;
    x86_run_inline(&ctx, &r);
    uc_mem_read(ctx.uc, dst_addr, dst_asm, DST_SZ);
    copy_menu_frame_pixels(dst_c + 5, src, 256, 1);
    if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
        fprintf(stderr, "FAIL copy_menu_frame_pixels exhaustive 0..255\n");
        exit(1);
    }

    const unsigned widths[] = { 1, 2, 3, 7, 16, 64, 320, 600 };
    const unsigned heights[] = { 1, 2, 5, 16 };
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
            r.ebx = dst_addr + 11;
            r.esi = src_addr;
            r.edx = w;
            r.ecx = h;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, dst_addr, dst_asm, DST_SZ);
            copy_menu_frame_pixels(dst_c + 11, src, w, h);
            if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
                fprintf(stderr, "FAIL copy_menu_frame_pixels(w=%u, h=%u)\n", w, h);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS copy_menu_frame_pixels: %llu cases (incl. all 256 byte values) matched\n",
           (unsigned long long)tested);
}

static void test_copy_dwords(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx, "cld\nrep movsd\n", NULL);

    enum { BUF_SZ = 4096 };
    static uint8_t dst_asm[BUF_SZ], dst_c[BUF_SZ], src[BUF_SZ];
    const unsigned counts[] = { 0, 1, 2, 3, 4, 7, 15, 16, 64, 255, 512, 1000 };
    uint64_t tested = 0;

    for (size_t ci = 0; ci < sizeof(counts) / sizeof(counts[0]); ci++) {
        for (unsigned off = 0; off < 4; off++) {
            unsigned cnt = counts[ci];
            fill_pattern(dst_asm, BUF_SZ);
            memcpy(dst_c, dst_asm, BUF_SZ);
            fill_pattern(src, BUF_SZ);

            uint32_t dst_addr = X86_DATA_ADDR;
            uint32_t src_addr = X86_DATA_ADDR + BUF_SZ;
            uc_mem_write(ctx.uc, dst_addr, dst_asm, BUF_SZ);
            uc_mem_write(ctx.uc, src_addr, src, BUF_SZ);

            x86_regs_t r = {0};
            r.edi = dst_addr + off;
            r.esi = src_addr + off;
            r.ecx = cnt;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, dst_addr, dst_asm, BUF_SZ);

            copy_dwords(dst_c + off, src + off, cnt);
            if (memcmp(dst_asm, dst_c, BUF_SZ) != 0) {
                fprintf(stderr, "FAIL copy_dwords(cnt=%u, off=%u)\n", cnt, off);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS copy_dwords: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

static void test_fill_dwords(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx, "cld\nrepne stosd\n", NULL);

    enum { BUF_SZ = 4096 };
    static uint8_t dst_asm[BUF_SZ], dst_c[BUF_SZ];
    const unsigned counts[] = { 0, 1, 2, 3, 4, 7, 16, 128, 1000 };
    const uint32_t vals[] = { 0, 0xFFFFFFFFu, 0x01020304u, 0xDEADBEEFu, 0x80000001u };
    uint64_t tested = 0;

    for (size_t ci = 0; ci < sizeof(counts) / sizeof(counts[0]); ci++) {
        for (size_t vi = 0; vi < sizeof(vals) / sizeof(vals[0]); vi++) {
            unsigned cnt = counts[ci];
            uint32_t val = vals[vi];
            fill_pattern(dst_asm, BUF_SZ);
            memcpy(dst_c, dst_asm, BUF_SZ);

            uc_mem_write(ctx.uc, X86_DATA_ADDR, dst_asm, BUF_SZ);
            x86_regs_t r = {0};
            r.edi = X86_DATA_ADDR + 3;
            r.eax = val;
            r.ecx = cnt;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, X86_DATA_ADDR, dst_asm, BUF_SZ);

            fill_dwords(dst_c + 3, val, cnt);
            if (memcmp(dst_asm, dst_c, BUF_SZ) != 0) {
                fprintf(stderr, "FAIL fill_dwords(cnt=%u, val=0x%08x)\n", cnt, val);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS fill_dwords: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

static void test_fill_words(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx, "cld\nrepne stosw\n", NULL);

    enum { BUF_SZ = 4096 };
    static uint8_t dst_asm[BUF_SZ], dst_c[BUF_SZ];
    const unsigned counts[] = { 0, 1, 2, 3, 4, 7, 16, 128, 2000 };
    const uint32_t vals[] = { 0, 0xFFFFu, 0x12345678u, 0xDEADBEEFu, 0x8001u };
    uint64_t tested = 0;

    for (size_t ci = 0; ci < sizeof(counts) / sizeof(counts[0]); ci++) {
        for (size_t vi = 0; vi < sizeof(vals) / sizeof(vals[0]); vi++) {
            unsigned cnt = counts[ci];
            uint32_t val = vals[vi];
            fill_pattern(dst_asm, BUF_SZ);
            memcpy(dst_c, dst_asm, BUF_SZ);

            uc_mem_write(ctx.uc, X86_DATA_ADDR, dst_asm, BUF_SZ);
            x86_regs_t r = {0};
            r.edi = X86_DATA_ADDR + 1;
            r.eax = val;
            r.ecx = cnt;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, X86_DATA_ADDR, dst_asm, BUF_SZ);

            fill_words(dst_c + 1, val, cnt);
            if (memcmp(dst_asm, dst_c, BUF_SZ) != 0) {
                fprintf(stderr, "FAIL fill_words(cnt=%u, val=0x%08x)\n", cnt, val);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS fill_words: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

int main(void) {
    test_copy_menu_frame_words();
    test_copy_race_frame_words();
    test_copy_menu_frame_pixels();
    test_copy_dwords();
    test_fill_dwords();
    test_fill_words();
    return 0;
}

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "x86_harness.h"

static uint64_t rng_state = 0xDEADBEEF87654321ULL;
static uint8_t next_u8(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (uint8_t)rng_state;
}

static void fill_pattern(uint8_t *buf, size_t n) {
    for (size_t i = 0; i < n; i++) buf[i] = next_u8();
}

static void clear_speedometer_ray_c(unsigned char *destination, int target_x, int start_x,
                                    int height, int value)
{
    unsigned char ch = (unsigned char)value;
    unsigned char rows = (unsigned char)height;
    int16_t delta = (int16_t)((uint16_t)((uint8_t)((uint8_t)target_x - (uint8_t)start_x)) << 8);
    int16_t step = (int16_t)((int32_t)delta / (int16_t)height);
    uint16_t accum = 0;

    do {
        int dx;
        accum = (uint16_t)(accum + (uint16_t)step);
        dx = (int)(signed char)(accum >> 8);
        if ((signed char)destination[dx] >= 64)
            destination[dx] = ch;
        destination++;
        if ((signed char)destination[dx] >= 64)
            destination[dx] = ch;
        destination += 511;
    } while (--rows != 0);
}

static void test_clear_speedometer_ray(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "mov ch, cl\n"
        "mov cl, bl\n"
        "sub al, dl\n"
        "shl ax, 8\n"
        "cwd\n"
        "idiv bx\n"
        "mov si, ax\n"
        "xor eax, eax\n"
        "1:\n"
        "add ax, si\n"
        "cwd\n"
        "shl edx, 16\n"
        "cwd\n"
        "mov dl, ah\n"
        "cmp byte ptr [edi+edx], 64\n"
        "jl 2f\n"
        "mov [edi+edx], ch\n"
        "2:\n"
        "inc edi\n"
        "cmp byte ptr [edi+edx], 64\n"
        "jl 3f\n"
        "mov [edi+edx], ch\n"
        "3:\n"
        "add edi, 511\n"
        "dec cl\n"
        "jnz 1b\n", NULL);

    enum { FB_SZ = 512 * 64 };
    static uint8_t fb_asm[FB_SZ], fb_c[FB_SZ];
    const int targets[] = { 0, 5, 15, 30, 56, 60, 127 };
    const int starts[]  = { 0, 10, 30, 45, 56 };
    const int heights[] = { 1, 2, 3, 5, 10, 27, 40 };
    uint64_t tested = 0;

    for (size_t ti = 0; ti < sizeof(targets) / sizeof(targets[0]); ti++) {
        for (size_t si = 0; si < sizeof(starts) / sizeof(starts[0]); si++) {
            for (size_t hi = 0; hi < sizeof(heights) / sizeof(heights[0]); hi++) {
                int tx = targets[ti], sx = starts[si], h = heights[hi];
                int val = (int)next_u8();
                fill_pattern(fb_asm, FB_SZ);
                memcpy(fb_c, fb_asm, FB_SZ);
                uc_mem_write(ctx.uc, X86_DATA_ADDR, fb_asm, FB_SZ);

                x86_regs_t r = {0};
                r.edi = X86_DATA_ADDR + 256;
                r.eax = (uint32_t)tx;
                r.edx = (uint32_t)sx;
                r.ebx = (uint32_t)h;
                r.ecx = (uint32_t)val;
                x86_run_inline(&ctx, &r);
                uc_mem_read(ctx.uc, X86_DATA_ADDR, fb_asm, FB_SZ);

                clear_speedometer_ray_c(fb_c + 256, tx, sx, h, val);
                if (memcmp(fb_asm, fb_c, FB_SZ) != 0) {
                    fprintf(stderr, "FAIL clear_speedometer_ray(tx=%d, sx=%d, h=%d)\n", tx, sx, h);
                    exit(1);
                }
                tested++;
            }
        }
    }
    x86_close(&ctx);
    printf("PASS clear_speedometer_ray: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

int main(void) {
    test_clear_speedometer_ray();
    return 0;
}

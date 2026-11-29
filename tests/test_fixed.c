#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "x86_harness.h"
#include "../src/fixed.h"

static uint64_t rng_state = 0x9E3779B97F4A7C15ULL;
static uint32_t next_u32(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (uint32_t)rng_state;
}

static const int32_t EDGE_VALS[] = {
    0, 1, -1, 2, -2, 3, -3, 15, -15, 16, -16, 255, -255, 256, -256,
    0x7FFF, -0x7FFF, 0x8000, -0x8000, 0xFFFF, -0xFFFF, 0x10000, -0x10000,
    0x10001, -0x10001, 0x7FFFFFFE, 0x7FFFFFFF, -0x7FFFFFFF, (int32_t)0x80000000u,
    (int32_t)0x80000001u, 0x12345678, -0x12345678, 0x00008000, -0x00008000
};
#define NUM_EDGE (sizeof(EDGE_VALS) / sizeof(EDGE_VALS[0]))

static void test_fixed_multiply(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "imul edx\n"
        "shrd eax, edx, 16\n", NULL);

    uint64_t tested = 0;
    for (size_t i = 0; i < NUM_EDGE; i++) {
        for (size_t j = 0; j < NUM_EDGE; j++) {
            int32_t a = EDGE_VALS[i], b = EDGE_VALS[j];
            x86_regs_t r = {0};
            r.eax = (uint32_t)a;
            r.edx = (uint32_t)b;
            x86_run_inline(&ctx, &r);
            int32_t c_res = fixed_multiply(a, b);
            if ((int32_t)r.eax != c_res) {
                fprintf(stderr, "FAIL fixed_multiply(%d, %d): asm=%d c=%d\n",
                        a, b, (int32_t)r.eax, c_res);
                exit(1);
            }
            tested++;
        }
    }
    for (int i = 0; i < 50000; i++) {
        int32_t a = (int32_t)next_u32();
        int32_t b = (int32_t)next_u32();
        x86_regs_t r = {0};
        r.eax = (uint32_t)a;
        r.edx = (uint32_t)b;
        x86_run_inline(&ctx, &r);
        int32_t c_res = fixed_multiply(a, b);
        if ((int32_t)r.eax != c_res) {
            fprintf(stderr, "FAIL fixed_multiply(%d, %d): asm=%d c=%d\n",
                    a, b, (int32_t)r.eax, c_res);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS fixed_multiply: %llu Unicorn differential tests matched\n",
           (unsigned long long)tested);
}

static void test_fixed_multiply_rounded(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "imul edx\n"
        "add eax, 0x8000\n"
        "adc edx, 0\n"
        "shrd eax, edx, 16\n", NULL);

    uint64_t tested = 0;
    for (size_t i = 0; i < NUM_EDGE; i++) {
        for (size_t j = 0; j < NUM_EDGE; j++) {
            int32_t a = EDGE_VALS[i], b = EDGE_VALS[j];
            x86_regs_t r = {0};
            r.eax = (uint32_t)a;
            r.edx = (uint32_t)b;
            x86_run_inline(&ctx, &r);
            int32_t c_res = fixed_multiply_rounded(a, b);
            if ((int32_t)r.eax != c_res) {
                fprintf(stderr, "FAIL fixed_multiply_rounded(%d, %d): asm=%d c=%d\n",
                        a, b, (int32_t)r.eax, c_res);
                exit(1);
            }
            tested++;
        }
    }
    for (int i = 0; i < 50000; i++) {
        int32_t a = (int32_t)next_u32();
        int32_t b = (int32_t)next_u32();
        x86_regs_t r = {0};
        r.eax = (uint32_t)a;
        r.edx = (uint32_t)b;
        x86_run_inline(&ctx, &r);
        int32_t c_res = fixed_multiply_rounded(a, b);
        if ((int32_t)r.eax != c_res) {
            fprintf(stderr, "FAIL fixed_multiply_rounded(%d, %d): asm=%d c=%d\n",
                    a, b, (int32_t)r.eax, c_res);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS fixed_multiply_rounded: %llu Unicorn differential tests matched\n",
           (unsigned long long)tested);
}

static void test_fixed_divide(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "xor eax, eax\n"
        "shrd eax, edx, 16\n"
        "sar edx, 16\n"
        "idiv ebx\n", NULL);

    uint64_t tested = 0;
    for (size_t i = 0; i < NUM_EDGE; i++) {
        for (size_t j = 0; j < NUM_EDGE; j++) {
            int32_t a = EDGE_VALS[i], b = EDGE_VALS[j];
            if (b == 0) continue;
            int64_t q = ((int64_t)a * 65536LL) / (int64_t)b;
            if (q < INT32_MIN || q > INT32_MAX) continue;
            x86_regs_t r = {0};
            r.edx = (uint32_t)a;
            r.ebx = (uint32_t)b;
            x86_run_inline(&ctx, &r);
            int32_t c_res = fixed_divide(a, b);
            if ((int32_t)r.eax != c_res) {
                fprintf(stderr, "FAIL fixed_divide(%d, %d): asm=%d c=%d\n",
                        a, b, (int32_t)r.eax, c_res);
                exit(1);
            }
            tested++;
        }
    }
    for (int i = 0; i < 50000; i++) {
        int32_t a = (int32_t)next_u32();
        int32_t b = (int32_t)next_u32();
        if (b == 0) continue;
        int64_t q = ((int64_t)a * 65536LL) / (int64_t)b;
        if (q < INT32_MIN || q > INT32_MAX) {
            /* Scale denominator up or numerator down so quotient fits */
            a >>= 16;
            q = ((int64_t)a * 65536LL) / (int64_t)b;
            if (q < INT32_MIN || q > INT32_MAX) continue;
        }
        x86_regs_t r = {0};
        r.edx = (uint32_t)a;
        r.ebx = (uint32_t)b;
        x86_run_inline(&ctx, &r);
        int32_t c_res = fixed_divide(a, b);
        if ((int32_t)r.eax != c_res) {
            fprintf(stderr, "FAIL fixed_divide(%d, %d): asm=%d c=%d\n",
                    a, b, (int32_t)r.eax, c_res);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS fixed_divide: %llu Unicorn differential tests matched\n",
           (unsigned long long)tested);
}

int main(void) {
    test_fixed_multiply();
    test_fixed_multiply_rounded();
    test_fixed_divide();
    return 0;
}

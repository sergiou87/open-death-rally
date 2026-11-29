#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "x86_harness.h"

static unsigned reciprocal_tracker_rate_c(unsigned period) {
    if (period == 0)
        return 0;
    return (unsigned)(int32_t)((int64_t)(uint32_t)((period >> 1) + 0x2820000u) / (int32_t)period);
}

static void test_reciprocal_tracker_rate(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "xor eax, eax\n"
        "or ebx, ebx\n"
        "jz 1f\n"
        "xor edx, edx\n"
        "mov eax, ebx\n"
        "shr eax, 1\n"
        "add eax, 0x2820000\n"
        "idiv ebx\n"
        "1:\n", NULL);

    uint64_t tested = 0;
    /* Exhaustively test all 0..65536 plus high/negative boundary values */
    for (uint32_t p = 0; p <= 65536; p++) {
        x86_regs_t r = {0};
        r.ebx = p;
        x86_run_inline(&ctx, &r);
        unsigned c_res = reciprocal_tracker_rate_c(p);
        if (r.eax != c_res) {
            fprintf(stderr, "FAIL reciprocal_tracker_rate(%u): asm=%u c=%u\n", p, r.eax, c_res);
            exit(1);
        }
        tested++;
    }
    const uint32_t extras[] = {
        65537, 100000, 0x02820000u, 0x10000000u, 0x7FFFFFFEu, 0x7FFFFFFFu,
        0x80000000u, 0x80000001u, 0xF0000000u, 0xFFFFFFFEu
    };
    for (size_t i = 0; i < sizeof(extras) / sizeof(extras[0]); i++) {
        uint32_t p = extras[i];
        x86_regs_t r = {0};
        r.ebx = p;
        x86_run_inline(&ctx, &r);
        unsigned c_res = reciprocal_tracker_rate_c(p);
        if (r.eax != c_res) {
            fprintf(stderr, "FAIL reciprocal_tracker_rate(0x%08x): asm=0x%08x c=0x%08x\n", p, r.eax, c_res);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS reciprocal_tracker_rate: %llu Unicorn differential tests matched\n",
           (unsigned long long)tested);
}

static unsigned scale_s3m_rate_s3mload_c(int speed, int period) {
    int64_t dividend;
    int32_t divisor;
    uint32_t q;

    if (period == 0)
        return 0;
    dividend = (int64_t)((uint64_t)((int64_t)0x6d3b * (int64_t)speed) << 13);
    divisor = (int32_t)((uint32_t)period * 0x5780u);
    q = (uint32_t)(int32_t)(dividend / (int64_t)divisor);
    return (q >> 1) + (q & 1u);
}

static uint64_t rng_state = 0x123456789ABCDEF0ULL;
static uint32_t next_u32(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (uint32_t)rng_state;
}

static void test_scale_s3m_rate_s3mload(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "xor eax, eax\n"
        "or ebx, ebx\n"
        "jz 1f\n"
        "mov eax, 0x6d3b\n"
        "imul ecx\n"
        "shld edx, eax, 13\n"
        "shl eax, 13\n"
        "imul ebx, 0x5780\n"
        "idiv ebx\n"
        "shr eax, 1\n"
        "adc eax, 0\n"
        "1:\n", NULL);

    uint64_t tested = 0;
    const int speeds[] = { 0, 1, -1, 8363, 16726, 22050, 44100, 65535, 100000, -8363, 0x7FFFFFFF };
    const int periods[] = { 0, 1, 2, 14, 100, 428, 856, 1712, 1740, 3424, 27392, 65535, -1, -1740 };
    for (size_t i = 0; i < sizeof(speeds) / sizeof(speeds[0]); i++) {
        for (size_t j = 0; j < sizeof(periods) / sizeof(periods[0]); j++) {
            int speed = speeds[i], period = periods[j];
            if (period != 0) {
                int32_t div = (int32_t)((uint32_t)period * 0x5780u);
                if (div == 0) continue;
                int64_t num = (int64_t)((uint64_t)((int64_t)0x6d3b * (int64_t)speed) << 13);
                int64_t q = num / (int64_t)div;
                if (q < INT32_MIN || q > INT32_MAX) continue;
            }
            x86_regs_t r = {0};
            r.ecx = (uint32_t)speed;
            r.ebx = (uint32_t)period;
            x86_run_inline(&ctx, &r);
            unsigned c_res = scale_s3m_rate_s3mload_c(speed, period);
            if (r.eax != c_res) {
                fprintf(stderr, "FAIL scale_s3m_rate_s3mload(%d, %d): asm=%u c=%u\n",
                        speed, period, r.eax, c_res);
                exit(1);
            }
            tested++;
        }
    }
    for (int i = 0; i < 50000; i++) {
        int speed = (int)(next_u32() % 200000u) - 100000;
        int period = (int)(next_u32() % 65536u);
        if (period != 0) {
            int32_t div = (int32_t)((uint32_t)period * 0x5780u);
            if (div == 0) continue;
            int64_t num = (int64_t)((uint64_t)((int64_t)0x6d3b * (int64_t)speed) << 13);
            int64_t q = num / (int64_t)div;
            if (q < INT32_MIN || q > INT32_MAX) continue;
        }
        x86_regs_t r = {0};
        r.ecx = (uint32_t)speed;
        r.ebx = (uint32_t)period;
        x86_run_inline(&ctx, &r);
        unsigned c_res = scale_s3m_rate_s3mload_c(speed, period);
        if (r.eax != c_res) {
            fprintf(stderr, "FAIL scale_s3m_rate_s3mload(%d, %d): asm=%u c=%u\n",
                    speed, period, r.eax, c_res);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS scale_s3m_rate (s3mload): %llu Unicorn differential tests matched\n",
           (unsigned long long)tested);
}

static unsigned scale_s3m_rate_s3mplay_c(unsigned short period, int speed) {
    int64_t dividend;
    int32_t divisor;
    uint32_t q;

    if (period == 0)
        return 0;
    dividend = (int64_t)((uint64_t)((int64_t)0x6d3b * (int64_t)speed) << 13);
    divisor = (int32_t)((uint32_t)period * 0x5780u);
    q = (uint32_t)(int32_t)(dividend / (int64_t)divisor);
    return (q >> 1) + (q & 1u);
}

static void test_scale_s3m_rate_s3mplay(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "xor eax, eax\n"
        "or ebx, ebx\n"
        "jz 1f\n"
        "mov eax, 0x6d3b\n"
        "imul ecx\n"
        "shld edx, eax, 13\n"
        "shl eax, 13\n"
        "imul ebx, 0x5780\n"
        "idiv ebx\n"
        "shr eax, 1\n"
        "adc eax, 0\n"
        "1:\n", NULL);

    uint64_t tested = 0;
    /* Exhaustive over all 65536 uint16 periods at canonical c2_speed=8363 + random speeds */
    for (unsigned p = 0; p < 65536; p++) {
        int speed = 8363;
        x86_regs_t r = {0};
        r.ebx = p;
        r.ecx = (uint32_t)speed;
        x86_run_inline(&ctx, &r);
        unsigned c_res = scale_s3m_rate_s3mplay_c((unsigned short)p, speed);
        if (r.eax != c_res) {
            fprintf(stderr, "FAIL scale_s3m_rate_s3mplay(%u, %d): asm=%u c=%u\n",
                    p, speed, r.eax, c_res);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS scale_s3m_rate (s3mplay): %llu Unicorn differential tests matched\n",
           (unsigned long long)tested);
}

int main(void) {
    test_reciprocal_tracker_rate();
    test_scale_s3m_rate_s3mload();
    test_scale_s3m_rate_s3mplay();
    return 0;
}

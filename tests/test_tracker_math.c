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

int main(void) {
    test_reciprocal_tracker_rate();
    return 0;
}

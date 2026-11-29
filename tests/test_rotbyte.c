#include <assert.h>
#include <stdio.h>
#include "x86_harness.h"
#include "../src/rotbyte.h"

static void test_rotate_byte_left(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "mov eax, [ebx]\n"
        "rol al, cl\n"
        "mov [ebx], eax\n", NULL);

    uint64_t tested = 0;
    for (unsigned val = 0; val < 256; val++) {
        for (unsigned cnt = 0; cnt < 256; cnt++) {
            uint8_t mem_asm[4] = { (uint8_t)val, 0xAA, 0x55, 0xCC };
            uint8_t mem_c[4]   = { (uint8_t)val, 0xAA, 0x55, 0xCC };

            uc_mem_write(ctx.uc, X86_DATA_ADDR, mem_asm, 4);
            x86_regs_t r = {0};
            r.ebx = X86_DATA_ADDR;
            r.ecx = cnt;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, X86_DATA_ADDR, mem_asm, 4);

            rotate_byte_left(&mem_c[0], cnt);

            if (memcmp(mem_asm, mem_c, 4) != 0) {
                fprintf(stderr, "FAIL rotate_byte_left(0x%02x, %u): asm=0x%02x c=0x%02x\n",
                        val, cnt, mem_asm[0], mem_c[0]);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS rotate_byte_left: %llu/%llu exhaustive inputs matched\n",
           (unsigned long long)tested, (unsigned long long)tested);
}

static void test_rotate_byte_right(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "mov eax, [ebx]\n"
        "ror al, cl\n"
        "mov [ebx], eax\n", NULL);

    uint64_t tested = 0;
    for (unsigned val = 0; val < 256; val++) {
        for (unsigned cnt = 0; cnt < 256; cnt++) {
            uint8_t mem_asm[4] = { (uint8_t)val, 0xAA, 0x55, 0xCC };
            uint8_t mem_c[4]   = { (uint8_t)val, 0xAA, 0x55, 0xCC };

            uc_mem_write(ctx.uc, X86_DATA_ADDR, mem_asm, 4);
            x86_regs_t r = {0};
            r.ebx = X86_DATA_ADDR;
            r.ecx = cnt;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, X86_DATA_ADDR, mem_asm, 4);

            rotate_byte_right(&mem_c[0], cnt);

            if (memcmp(mem_asm, mem_c, 4) != 0) {
                fprintf(stderr, "FAIL rotate_byte_right(0x%02x, %u): asm=0x%02x c=0x%02x\n",
                        val, cnt, mem_asm[0], mem_c[0]);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS rotate_byte_right: %llu/%llu exhaustive inputs matched\n",
           (unsigned long long)tested, (unsigned long long)tested);
}

int main(void) {
    test_rotate_byte_left();
    test_rotate_byte_right();
    return 0;
}

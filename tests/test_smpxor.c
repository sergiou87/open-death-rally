#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "x86_harness.h"
#include "../src/smpxor_c.c"

int main(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_load_asm(&ctx, "src/smpxor.s", NULL, "-e xor_sample_bytes_");
    uint32_t fn = x86_sym("xor_sample_bytes_");

    enum { BUF_SZ = 512 };
    uint8_t buf_asm[BUF_SZ], buf_c[BUF_SZ];
    uint32_t addr = X86_DATA_ADDR;
    uint64_t tested = 0;

    /* 1. All 4 alignments x lengths 1..33 x several masks */
    uint8_t masks[] = {0x00, 0x01, 0x55, 0x7f, 0x80, 0xaa, 0xff};
    for (unsigned align = 0; align < 4; align++) {
        for (unsigned len = 1; len <= 33; len++) {
            for (size_t im = 0; im < sizeof(masks); im++) {
                for (int i = 0; i < BUF_SZ; i++) buf_asm[i] = (uint8_t)(i * 37 + 13);
                memcpy(buf_c, buf_asm, BUF_SZ);
                uc_mem_write(ctx.uc, addr, buf_asm, BUF_SZ);

                x86_regs_t r = {0};
                r.edi = addr + align;
                r.ecx = len;
                r.eax = masks[im];
                x86_call_func(&ctx, fn, &r, NULL, 0);
                uc_mem_read(ctx.uc, addr, buf_asm, BUF_SZ);

                xor_sample_bytes(buf_c + align, len, masks[im]);
                if (memcmp(buf_asm, buf_c, BUF_SZ) != 0) {
                    fprintf(stderr, "FAIL xor_sample_bytes(align=%u,len=%u,mask=0x%02x)\n",
                            align, len, masks[im]);
                    return 1;
                }
                tested++;
            }
        }
    }

    /* 2. Exhaustive all 256 byte values x all 256 masks = 65,536 combinations */
    for (unsigned mask = 0; mask < 256; mask++) {
        memset(buf_asm, 0xCC, BUF_SZ);
        for (int i = 0; i < 256; i++) buf_asm[1 + i] = (uint8_t)i;
        memcpy(buf_c, buf_asm, BUF_SZ);
        uc_mem_write(ctx.uc, addr, buf_asm, BUF_SZ);

        x86_regs_t r = {0};
        r.edi = addr + 1;
        r.ecx = 256;
        r.eax = mask;
        x86_call_func(&ctx, fn, &r, NULL, 0);
        uc_mem_read(ctx.uc, addr, buf_asm, BUF_SZ);

        xor_sample_bytes(buf_c + 1, 256, (unsigned char)mask);
        if (memcmp(buf_asm, buf_c, BUF_SZ) != 0) {
            fprintf(stderr, "FAIL xor_sample_bytes(all256, mask=0x%02x)\n", mask);
            return 1;
        }
        tested++;
    }

    x86_close(&ctx);
    printf("PASS xor_sample_bytes: %llu cases (incl. all 65536 byte x mask pairs) matched\n",
           (unsigned long long)tested);
    return 0;
}

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "x86_harness.h"

/*
 * Differential test for native_software_position (src/softpos.c).
 */

static uint32_t native_software_position_c(uint32_t voice,
                                           const uint32_t *channel_sample,
                                           const uint8_t *history_flags,
                                           const uint32_t *history_a,
                                           uint32_t sample_start,
                                           uint32_t sample_loop_end) {
    if (!channel_sample[voice]) return 0;
    if (history_flags[voice] != 0) {
        return (uint32_t)((0u - (history_a[voice] - sample_loop_end)) + sample_loop_end);
    }
    return (uint32_t)(history_a[voice] - sample_start);
}

int main(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);

    /* Layout in X86_DATA_ADDR:
     * +0x000: mixer_channel_sample[32] (128 bytes)
     * +0x100: soft_history_flags[32]   (32 bytes)
     * +0x200: soft_history_a[32]       (128 bytes)
     * +0x300: sample struct (17 bytes: start, end, loop_start, loop_end, flags)
     */
    const uint32_t sym_ch   = X86_DATA_ADDR + 0x000;
    const uint32_t sym_flg  = X86_DATA_ADDR + 0x100;
    const uint32_t sym_ha   = X86_DATA_ADDR + 0x200;
    const uint32_t sym_smp  = X86_DATA_ADDR + 0x300;

    char asm_buf[1024];
    snprintf(asm_buf, sizeof(asm_buf),
        "mov ebx, dword ptr [0x%x + eax*4]\n"
        "or ebx, ebx\n"
        "jnz 1f\n"
        "xor eax, eax\n"
        "jmp 3f\n"
        "1:\n"
        "cmp byte ptr [0x%x + eax], 0\n"
        "jz 2f\n"
        "mov eax, dword ptr [0x%x + eax*4]\n"
        "sub eax, [ebx + 12]\n"
        "neg eax\n"
        "add eax, [ebx + 12]\n"
        "jmp 3f\n"
        "2:\n"
        "mov eax, dword ptr [0x%x + eax*4]\n"
        "sub eax, [ebx]\n"
        "3:\n",
        sym_ch, sym_flg, sym_ha, sym_ha);
    x86_asm_snippet(&ctx, asm_buf, NULL);

    uint32_t ch[32] = {0};
    uint8_t flg[32] = {0};
    uint32_t ha[32] = {0};
    uint32_t smp[4] = {0};

    uint32_t vals[] = {0, 1, 0x1000, 0x12345678, 0x7fffffff, 0x80000000u, 0xfffffffe, 0xffffffffu};
    uint64_t tested = 0;

    /* Test all 32 voices, null & non-null sample, flags 0/1/0x80/0xff, all boundary values */
    for (uint32_t voice = 0; voice < 32; voice++) {
        /* Null sample */
        memset(ch, 0, sizeof(ch));
        uc_mem_write(ctx.uc, sym_ch, ch, sizeof(ch));
        x86_regs_t r = {0};
        r.eax = voice;
        x86_run_inline(&ctx, &r);
        uint32_t c_res = native_software_position_c(voice, ch, flg, ha, 0, 0);
        if (r.eax != c_res) {
            fprintf(stderr, "FAIL null voice=%u: asm=%u c=%u\n", voice, r.eax, c_res);
            return 1;
        }
        tested++;
    }

    uint8_t flag_vals[] = {0, 1, 2, 0x7f, 0x80, 0xff};
    for (size_t ifl = 0; ifl < sizeof(flag_vals); ifl++) {
        for (size_t ia = 0; ia < sizeof(vals)/sizeof(vals[0]); ia++) {
            for (size_t ib = 0; ib < sizeof(vals)/sizeof(vals[0]); ib++) {
                uint32_t voice = (uint32_t)((ifl + ia + ib) & 31);
                ch[voice] = sym_smp;
                flg[voice] = flag_vals[ifl];
                ha[voice] = vals[ia];
                smp[0] = vals[ib];
                smp[3] = vals[ib];
                uc_mem_write(ctx.uc, sym_ch, ch, sizeof(ch));
                uc_mem_write(ctx.uc, sym_flg, flg, sizeof(flg));
                uc_mem_write(ctx.uc, sym_ha, ha, sizeof(ha));
                uc_mem_write(ctx.uc, sym_smp, smp, sizeof(smp));

                x86_regs_t r = {0};
                r.eax = voice;
                x86_run_inline(&ctx, &r);
                uint32_t c_res = native_software_position_c(voice, ch, flg, ha, smp[0], smp[3]);
                if (r.eax != c_res) {
                    fprintf(stderr, "FAIL voice=%u flg=%u ha=0x%x base=0x%x: asm=0x%x c=0x%x\n",
                            voice, flg[voice], ha[voice], vals[ib], r.eax, c_res);
                    return 1;
                }
                tested++;
            }
        }
    }

    x86_close(&ctx);
    printf("PASS native_software_position: %llu cases matched\n", (unsigned long long)tested);
    return 0;
}

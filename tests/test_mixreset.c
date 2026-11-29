#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "x86_harness.h"

struct MixerSample { int dummy; };

unsigned short mixer_sample_ids[32];
int mixer_channel_mode[32];
int mixer_channel_pitch[32];
int mixer_channel_volume[32];
unsigned char mixer_channel_flags[32];
struct MixerSample *mixer_channel_sample[32];

unsigned soft_history_a[32];
unsigned soft_history_b[32];
unsigned char soft_history_flags[32];
unsigned soft_tick_accumulator;

int *soft_volume_table;
int soft_gain;

extern void reset_mixer_channels(void);

static void test_reset_mixer_channels(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);

    enum {
        O_IDS   = 0x000,
        O_MODE  = 0x100,
        O_PITCH = 0x200,
        O_VOL   = 0x300,
        O_FLAGS = 0x400,
        O_SMP   = 0x500,
    };
    char ld[1024];
    snprintf(ld, sizeof(ld),
        "-e reset_mixer_channels_ "
        "--defsym _mixer_sample_ids=0x%x "
        "--defsym _mixer_channel_mode=0x%x "
        "--defsym _mixer_channel_pitch=0x%x "
        "--defsym _mixer_channel_volume=0x%x "
        "--defsym _mixer_channel_flags=0x%x "
        "--defsym _mixer_channel_sample=0x%x",
        X86_DATA_ADDR + O_IDS, X86_DATA_ADDR + O_MODE,
        X86_DATA_ADDR + O_PITCH, X86_DATA_ADDR + O_VOL,
        X86_DATA_ADDR + O_FLAGS, X86_DATA_ADDR + O_SMP);
    x86_load_asm(&ctx, "src/mixreset.s", "--defsym OPERATION=0", ld);
    uint32_t fn = x86_sym("reset_mixer_channels_");

    uint8_t dirty[0x600];
    memset(dirty, 0xA5, sizeof(dirty));
    uc_mem_write(ctx.uc, X86_DATA_ADDR, dirty, sizeof(dirty));

    memset(mixer_sample_ids, 0xA5, sizeof(mixer_sample_ids));
    memset(mixer_channel_mode, 0xA5, sizeof(mixer_channel_mode));
    memset(mixer_channel_pitch, 0xA5, sizeof(mixer_channel_pitch));
    memset(mixer_channel_volume, 0xA5, sizeof(mixer_channel_volume));
    memset(mixer_channel_flags, 0xA5, sizeof(mixer_channel_flags));
    memset(mixer_channel_sample, 0xA5, sizeof(mixer_channel_sample));

    x86_regs_t r = {0};
    x86_call_func(&ctx, fn, &r, NULL, 0);
    uc_mem_read(ctx.uc, X86_DATA_ADDR, dirty, sizeof(dirty));

    reset_mixer_channels();

    uint16_t asm_ids[32]; int32_t asm_mode[32], asm_pitch[32], asm_vol[32];
    uint8_t asm_flags[32]; uint32_t asm_smp[32];
    memcpy(asm_ids, dirty + O_IDS, sizeof(asm_ids));
    memcpy(asm_mode, dirty + O_MODE, sizeof(asm_mode));
    memcpy(asm_pitch, dirty + O_PITCH, sizeof(asm_pitch));
    memcpy(asm_vol, dirty + O_VOL, sizeof(asm_vol));
    memcpy(asm_flags, dirty + O_FLAGS, sizeof(asm_flags));
    memcpy(asm_smp, dirty + O_SMP, sizeof(asm_smp));

    for (int i = 0; i < 32; i++) {
        if (asm_ids[i] != mixer_sample_ids[i] ||
            asm_mode[i] != mixer_channel_mode[i] ||
            asm_pitch[i] != mixer_channel_pitch[i] ||
            asm_vol[i] != mixer_channel_volume[i] ||
            asm_flags[i] != mixer_channel_flags[i] ||
            asm_smp[i] != (mixer_channel_sample[i] ? 1u : 0u)) {
            fprintf(stderr, "FAIL reset_mixer_channels(ch=%d)\n", i);
            exit(1);
        }
    }
    x86_close(&ctx);
    printf("PASS reset_mixer_channels: all 32 channels matched\n");
}

int main(void) {
    test_reset_mixer_channels();
    return 0;
}

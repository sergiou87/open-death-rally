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

unsigned char *soft_history_a[32];
unsigned soft_history_b[32];
unsigned char soft_history_flags[32];
unsigned soft_tick_accumulator;

int *soft_volume_table;
int soft_gain;

extern void reset_mixer_channels(void);
extern void reset_software_mixer(void);
extern void build_software_mixer_tables(void);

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

static void test_reset_software_mixer(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);

    enum { O_HA = 0x000, O_HB = 0x100, O_FLG = 0x200, O_ACC = 0x300 };
    char ld[512];
    snprintf(ld, sizeof(ld),
        "-e reset_software_mixer_ "
        "--defsym _soft_history_a=0x%x "
        "--defsym _soft_history_b=0x%x "
        "--defsym _soft_history_flags=0x%x "
        "--defsym _soft_tick_accumulator=0x%x",
        X86_DATA_ADDR + O_HA, X86_DATA_ADDR + O_HB,
        X86_DATA_ADDR + O_FLG, X86_DATA_ADDR + O_ACC);
    x86_load_asm(&ctx, "src/mixreset.s", "--defsym OPERATION=1", ld);
    uint32_t fn = x86_sym("reset_software_mixer_");

    uint8_t dirty[0x400];
    memset(dirty, 0x5A, sizeof(dirty));
    uc_mem_write(ctx.uc, X86_DATA_ADDR, dirty, sizeof(dirty));

    memset(soft_history_a, 0x5A, sizeof(soft_history_a));
    memset(soft_history_b, 0x5A, sizeof(soft_history_b));
    memset(soft_history_flags, 0x5A, sizeof(soft_history_flags));
    soft_tick_accumulator = 0x5A5A5A5Au;

    x86_regs_t r = {0};
    x86_call_func(&ctx, fn, &r, NULL, 0);
    uc_mem_read(ctx.uc, X86_DATA_ADDR, dirty, sizeof(dirty));

    reset_software_mixer();

    uint32_t asm_ha[32], asm_hb[32], asm_acc;
    uint8_t asm_flg[32];
    memcpy(asm_ha, dirty + O_HA, sizeof(asm_ha));
    memcpy(asm_hb, dirty + O_HB, sizeof(asm_hb));
    memcpy(asm_flg, dirty + O_FLG, sizeof(asm_flg));
    memcpy(&asm_acc, dirty + O_ACC, 4);

    if (asm_acc != soft_tick_accumulator) {
        fprintf(stderr, "FAIL reset_software_mixer(acc)\n");
        exit(1);
    }
    for (int i = 0; i < 32; i++) {
        if ((uintptr_t)asm_ha[i] != (uintptr_t)soft_history_a[i] ||
            asm_hb[i] != soft_history_b[i] ||
            asm_flg[i] != soft_history_flags[i]) {
            fprintf(stderr, "FAIL reset_software_mixer(ch=%d)\n", i);
            exit(1);
        }
    }
    x86_close(&ctx);
    printf("PASS reset_software_mixer: all 32 channels + accumulator matched\n");
}

static void test_build_software_mixer_tables(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);

    enum {
        O_VOL_PTR   = 0x0000,
        O_GAIN      = 0x0004,
        O_VOL_PATCH = 0x0010, /* null-terminated patch list (empty) */
        O_RND_PATCH = 0x0020, /* null-terminated patch list (empty) */
        O_RND_PTR   = 0x0030,
        O_VOL_TBL   = 0x1000, /* 128 * 256 * 4 = 131072 bytes */
    };
    char ld[1024];
    snprintf(ld, sizeof(ld),
        "-e build_software_mixer_tables_ "
        "--defsym _soft_volume_table=0x%x "
        "--defsym _soft_gain=0x%x "
        "--defsym _soft_volume_patch_slots=0x%x "
        "--defsym _soft_round_patch_slots=0x%x "
        "--defsym _soft_round_table=0x%x",
        X86_DATA_ADDR + O_VOL_PTR, X86_DATA_ADDR + O_GAIN,
        X86_DATA_ADDR + O_VOL_PATCH, X86_DATA_ADDR + O_RND_PATCH,
        X86_DATA_ADDR + O_RND_PTR);
    x86_load_asm(&ctx, "src/mixreset.s", "--defsym OPERATION=2", ld);
    uint32_t fn = x86_sym("build_software_mixer_tables_");

    uint32_t tbl_addr = X86_DATA_ADDR + O_VOL_TBL;
    uint32_t zero = 0;
    uc_mem_write(ctx.uc, X86_DATA_ADDR + O_VOL_PTR, &tbl_addr, 4);
    uc_mem_write(ctx.uc, X86_DATA_ADDR + O_VOL_PATCH, &zero, 4);
    uc_mem_write(ctx.uc, X86_DATA_ADDR + O_RND_PATCH, &zero, 4);
    uc_mem_write(ctx.uc, X86_DATA_ADDR + O_RND_PTR, &zero, 4);

    static int32_t tbl_asm[128 * 256], tbl_c[128 * 256];
    soft_volume_table = (int *)tbl_c;

    int32_t gains[] = {
        0, 1, 0x100, 0x4000, 0x8000, 0x10000, 0x12345, 0x20000,
        0x7fffffff, -1, -0x10000, (int32_t)0x80000000u
    };
    uint64_t tested = 0;

    for (size_t i = 0; i < sizeof(gains)/sizeof(gains[0]); i++) {
        int32_t g = gains[i];
        soft_gain = g;
        uc_mem_write(ctx.uc, X86_DATA_ADDR + O_GAIN, &g, 4);

        x86_regs_t r = {0};
        x86_call_func(&ctx, fn, &r, NULL, 0);
        uc_mem_read(ctx.uc, tbl_addr, tbl_asm, sizeof(tbl_asm));

        build_software_mixer_tables();
        if (memcmp(tbl_asm, tbl_c, sizeof(tbl_asm)) != 0) {
            fprintf(stderr, "FAIL build_software_mixer_tables(gain=0x%x)\n", (uint32_t)g);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS build_software_mixer_tables: %llu gains x 32768 entries matched byte-for-byte\n",
           (unsigned long long)tested);
}

int main(void) {
    test_reset_mixer_channels();
    test_reset_software_mixer();
    test_build_software_mixer_tables();
    return 0;
}

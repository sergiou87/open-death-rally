#include "x86_harness.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma pack(push, 1)
struct MixerSample {
    unsigned char *start;
    unsigned char *end;
    unsigned char *loop_start;
    unsigned char *loop_end;
    unsigned char flags;
};

struct MixerSample32 {
    uint32_t start;
    uint32_t end;
    uint32_t loop_start;
    uint32_t loop_end;
    uint8_t flags;
};
#pragma pack(pop)

/* Globals consumed by src/softmix_c.c */
unsigned short sound_rate = 22050;
unsigned short mixer_tick_period = 250;
unsigned mixer_channel_count = 0;
struct MixerSample **mixer_samples = NULL;
void (*mixer_callback_a)(void) = NULL;
void (*mixer_callback_b)(void) = NULL;

unsigned short mixer_sample_ids[32];
int mixer_channel_mode[32];
int mixer_channel_pitch[32];
int mixer_channel_volume[32];
int mixer_channel_gain[32];
int mixer_channel_pan[32];
unsigned char mixer_channel_flags[32];
struct MixerSample *mixer_channel_sample[32];

unsigned soft_rate_step = 0;
void *soft_work_a = NULL;
void *soft_work_b = NULL;
void *soft_volume_table = NULL;
unsigned char *soft_clip_table = NULL;
signed char *soft_round_table = NULL;
unsigned char soft_interpolation_enabled = 0;
unsigned char soft_flag_a = 0;
unsigned char soft_flag_b = 0;
unsigned char soft_flag_c = 0;

void *soft_output_a = NULL;
void *soft_output_b = NULL;
unsigned soft_requested_frames = 0;
unsigned soft_remaining_frames = 0;
unsigned soft_tick_accumulator = 0;
unsigned soft_tick_frames = 0;
unsigned soft_output_offset = 0;
unsigned soft_volume_index_a = 0;
unsigned soft_volume_index_b = 0;
unsigned soft_step_whole = 0;
unsigned soft_step_fraction = 0;
unsigned soft_step_fixed = 0;
unsigned soft_run_frames = 0;

unsigned char *soft_history_a[32];
unsigned soft_history_b[32];
unsigned char soft_history_flags[32];

extern void render_software_mixer(unsigned frames, void *output_a, void *output_b);

/* Host backing buffers */
static uint8_t c_vol_buf[0x23e00];
static int8_t c_round_buf[0x3fe0];
static uint8_t c_sample_pool[4][256];
static struct MixerSample c_samples[4];
static struct MixerSample *c_sample_ptrs[4];
static uint8_t c_out_a[4096], c_out_b[4096];
static uint8_t asm_out_a[4096], asm_out_b[4096];

/* Guest memory layout in X86_DATA_ADDR (0x00400000) */
#define G_VOL_TABLE   (X86_DATA_ADDR + 0x000000u) /* 0x23e00 */
#define G_CLIP_BASE   (G_VOL_TABLE   + 0x020000u)
#define G_CLIP_TABLE  (G_CLIP_BASE   + 0x001000u)
#define G_WORK_A      (G_VOL_TABLE   + 0x022000u)
#define G_WORK_B      (G_VOL_TABLE   + 0x022f00u)
#define G_ROUND_TABLE (X86_DATA_ADDR + 0x030000u) /* 0x3fe0 */
#define G_SAMPLE_POOL (X86_DATA_ADDR + 0x040000u) /* 4 * 256 */
#define G_SAMPLES     (X86_DATA_ADDR + 0x050000u) /* 4 * sizeof(MixerSample32) */
#define G_SAMPLE_PTRS (X86_DATA_ADDR + 0x051000u) /* 4 * 4 */
#define G_OUT_A       (X86_DATA_ADDR + 0x060000u) /* 4096 */
#define G_OUT_B       (X86_DATA_ADDR + 0x062000u) /* 4096 */
#define G_CB_COUNTER  (X86_DATA_ADDR + 0x064000u) /* 2 * uint32_t */
#define G_CB_STUB_A   (X86_DATA_ADDR + 0x065000u) /* small x86 stub */
#define G_CB_STUB_B   (X86_DATA_ADDR + 0x065100u) /* small x86 stub */

/* External symbols in X86_DATA_ADDR + 0x070000 */
#define G_EXT_BASE            (X86_DATA_ADDR + 0x070000u)
#define G_MIXER_CB_A          (G_EXT_BASE + 0x0000u)
#define G_MIXER_CB_B          (G_EXT_BASE + 0x0004u)
#define G_MIXER_TICK_PERIOD   (G_EXT_BASE + 0x0008u)
#define G_SOUND_RATE          (G_EXT_BASE + 0x000cu)
#define G_MIXER_CHANNEL_COUNT (G_EXT_BASE + 0x0010u)
#define G_MIXER_SAMPLES       (G_EXT_BASE + 0x0014u)
#define G_SOFT_GAIN           (G_EXT_BASE + 0x0018u)
#define G_MIXER_SAMPLE_IDS    (G_EXT_BASE + 0x0100u)
#define G_MIXER_CHANNEL_MODE  (G_EXT_BASE + 0x0200u)
#define G_MIXER_CHANNEL_PITCH (G_EXT_BASE + 0x0300u)
#define G_MIXER_CHANNEL_VOL   (G_EXT_BASE + 0x0400u)
#define G_MIXER_CHANNEL_GAIN  (G_EXT_BASE + 0x0500u)
#define G_MIXER_CHANNEL_PAN   (G_EXT_BASE + 0x0600u)
#define G_MIXER_CHANNEL_FLAGS (G_EXT_BASE + 0x0700u)
#define G_MIXER_CHANNEL_SMP   (G_EXT_BASE + 0x0800u)

/* Resolved symbols from softmix.s */
static uint32_t sym_render, sym_reset;
static uint32_t sym_vol_patch_slots, sym_round_patch_slots;
static uint32_t sym_soft_rate_step, sym_soft_work_a, sym_soft_work_b;
static uint32_t sym_soft_volume_table, sym_soft_clip_table, sym_soft_round_table;
static uint32_t sym_soft_interp, sym_soft_flag_a, sym_soft_flag_b, sym_soft_flag_c;
static uint32_t sym_soft_tick_acc, sym_soft_hist_a, sym_soft_hist_b, sym_soft_hist_flags;

static uint32_t c_cb_count_a = 0, c_cb_count_b = 0;
static int dynamic_cb_mode = 0;

static void c_callback_a(void) {
    ++c_cb_count_a;
    if (!dynamic_cb_mode) return;
    if (c_cb_count_a == 1) {
        mixer_sample_ids[1] = 2;
        mixer_channel_pitch[1] = 0x16000;
        mixer_channel_volume[1] = 0x0e000;
        mixer_channel_gain[1] = 0x10000;
        mixer_channel_pan[1] = 0x3000;
    } else if (c_cb_count_a == 2) {
        mixer_channel_volume[0] = 0;
        mixer_channel_pan[1] = 0xd000;
        mixer_channel_pitch[1] = 0x0c000;
        mixer_sample_ids[2] = 3;
        mixer_channel_pitch[2] = 0x11000;
        mixer_channel_volume[2] = 0x0b000;
        mixer_channel_gain[2] = 0x10000;
        mixer_channel_pan[2] = 0x8000;
    } else if (c_cb_count_a == 3) {
        mixer_sample_ids[1] = 0xffffu;
    }
}
static void c_callback_b(void) { ++c_cb_count_b; }

static void guest_cb_a_hook(uc_engine *uc, uint64_t address, uint32_t size, void *user_data) {
    (void)address; (void)size; (void)user_data;
    if (!dynamic_cb_mode) return;
    uint32_t cnt = 0;
    uc_mem_read(uc, G_CB_COUNTER, &cnt, 4);
    uint32_t tick = cnt + 1; /* fires before inc [G_CB_COUNTER] */
    if (tick == 1) {
        uint16_t sid = 2;
        int32_t pitch = 0x16000, vol = 0x0e000, gain = 0x10000, pan = 0x3000;
        uc_mem_write(uc, G_MIXER_SAMPLE_IDS + 1 * 2, &sid, 2);
        uc_mem_write(uc, G_MIXER_CHANNEL_PITCH + 1 * 4, &pitch, 4);
        uc_mem_write(uc, G_MIXER_CHANNEL_VOL + 1 * 4, &vol, 4);
        uc_mem_write(uc, G_MIXER_CHANNEL_GAIN + 1 * 4, &gain, 4);
        uc_mem_write(uc, G_MIXER_CHANNEL_PAN + 1 * 4, &pan, 4);
    } else if (tick == 2) {
        uint16_t sid2 = 3;
        int32_t vol0 = 0, pan1 = 0xd000, pitch1 = 0x0c000;
        int32_t pitch2 = 0x11000, vol2 = 0x0b000, gain2 = 0x10000, pan2 = 0x8000;
        uc_mem_write(uc, G_MIXER_CHANNEL_VOL + 0 * 4, &vol0, 4);
        uc_mem_write(uc, G_MIXER_CHANNEL_PAN + 1 * 4, &pan1, 4);
        uc_mem_write(uc, G_MIXER_CHANNEL_PITCH + 1 * 4, &pitch1, 4);
        uc_mem_write(uc, G_MIXER_SAMPLE_IDS + 2 * 2, &sid2, 2);
        uc_mem_write(uc, G_MIXER_CHANNEL_PITCH + 2 * 4, &pitch2, 4);
        uc_mem_write(uc, G_MIXER_CHANNEL_VOL + 2 * 4, &vol2, 4);
        uc_mem_write(uc, G_MIXER_CHANNEL_GAIN + 2 * 4, &gain2, 4);
        uc_mem_write(uc, G_MIXER_CHANNEL_PAN + 2 * 4, &pan2, 4);
    } else if (tick == 3) {
        uint16_t sid1 = 0xffffu;
        uc_mem_write(uc, G_MIXER_SAMPLE_IDS + 1 * 2, &sid1, 2);
    }
}

static void init_tables_host(int32_t gain) {
    memset(c_vol_buf, 0, sizeof(c_vol_buf));
    soft_volume_table = c_vol_buf;
    soft_clip_table = c_vol_buf + 0x20000;
    soft_work_a = c_vol_buf + 0x22000;
    soft_work_b = c_vol_buf + 0x22f00;

    unsigned char *cursor = soft_clip_table;
    while (cursor != soft_clip_table + 0xf81) *cursor++ = 0;
    for (int i = 1; i != 254; ++i) *cursor++ = (unsigned char)i;
    while (cursor != soft_clip_table + 0x2000) *cursor++ = 255;
    soft_clip_table += 0x1000;

    for (int level = -255; level <= 255; ++level)
        for (int weight = 0; weight < 32; ++weight)
            c_round_buf[(level + 255) * 32 + weight] =
                (int8_t)((level * 65536 * weight / 32 + 0x8000) >> 16);
    soft_round_table = c_round_buf;

    int32_t *out = (int32_t *)soft_volume_table;
    for (int32_t level = 0x20000; level <= 0x1000000; level += 0x20000) {
        int32_t scaled = (int32_t)((uint64_t)((int64_t)level * (int64_t)gain) >> 16);
        for (int32_t sample = -0x10000; sample < 0x10000; sample += 0x200)
            *out++ = (int32_t)((uint64_t)((int64_t)scaled * (int64_t)sample) >> 16);
    }
}

static void init_samples(void) {
    /* Sample 0: all 256 byte values (0..255), one-shot */
    for (int i = 0; i < 256; ++i) c_sample_pool[0][i] = (uint8_t)i;
    c_samples[0] = (struct MixerSample){
        c_sample_pool[0], c_sample_pool[0] + 64,
        c_sample_pool[0], c_sample_pool[0] + 64, 0
    };

    /* Sample 1: forward loop [8..40) */
    for (int i = 0; i < 256; ++i) c_sample_pool[1][i] = (uint8_t)((i * 37 + 13) & 0xff);
    c_samples[1] = (struct MixerSample){
        c_sample_pool[1], c_sample_pool[1] + 40,
        c_sample_pool[1] + 8, c_sample_pool[1] + 40, 1
    };

    /* Sample 2: ping-pong loop [10..34), flags=2 */
    for (int i = 0; i < 256; ++i) c_sample_pool[2][i] = (uint8_t)((i * 73 + 199) & 0xff);
    c_samples[2] = (struct MixerSample){
        c_sample_pool[2], c_sample_pool[2] + 34,
        c_sample_pool[2] + 10, c_sample_pool[2] + 34, 2
    };

    /* Sample 3: loud square wave for clipping stress, forward loop [0..32), flags=1 */
    for (int i = 0; i < 256; ++i) c_sample_pool[3][i] = (i & 4) ? 0xff : 0x00;
    c_samples[3] = (struct MixerSample){
        c_sample_pool[3], c_sample_pool[3] + 32,
        c_sample_pool[3], c_sample_pool[3] + 32, 1
    };

    for (int i = 0; i < 4; ++i) c_sample_ptrs[i] = &c_samples[i];
    mixer_samples = c_sample_ptrs;
}

static void sync_samples_to_guest(x86_ctx_t *ctx) {
    for (int i = 0; i < 4; ++i) {
        uint32_t pool_addr = G_SAMPLE_POOL + (uint32_t)i * 256u;
        uc_mem_write(ctx->uc, pool_addr, c_sample_pool[i], 256);
        struct MixerSample32 s32;
        s32.start      = pool_addr + (uint32_t)(c_samples[i].start - c_sample_pool[i]);
        s32.end        = pool_addr + (uint32_t)(c_samples[i].end - c_sample_pool[i]);
        s32.loop_start = pool_addr + (uint32_t)(c_samples[i].loop_start - c_sample_pool[i]);
        s32.loop_end   = pool_addr + (uint32_t)(c_samples[i].loop_end - c_sample_pool[i]);
        s32.flags      = c_samples[i].flags;
        uint32_t s_addr = G_SAMPLES + (uint32_t)i * (uint32_t)sizeof(struct MixerSample32);
        uc_mem_write(ctx->uc, s_addr, &s32, sizeof(s32));
        uc_mem_write(ctx->uc, G_SAMPLE_PTRS + (uint32_t)i * 4u, &s_addr, 4);
    }
    uint32_t ptrs = G_SAMPLE_PTRS;
    uc_mem_write(ctx->uc, G_MIXER_SAMPLES, &ptrs, 4);
}

static void init_guest_callbacks(x86_ctx_t *ctx) {
    /* inc dword ptr [G_CB_COUNTER + 0]; ret  ->  ff 05 <addr32> c3 */
    uint8_t stub_a[7] = { 0xff, 0x05, 0, 0, 0, 0, 0xc3 };
    uint32_t ca = G_CB_COUNTER;
    memcpy(stub_a + 2, &ca, 4);
    uc_mem_write(ctx->uc, G_CB_STUB_A, stub_a, sizeof(stub_a));

    uint8_t stub_b[7] = { 0xff, 0x05, 0, 0, 0, 0, 0xc3 };
    uint32_t cb = G_CB_COUNTER + 4u;
    memcpy(stub_b + 2, &cb, 4);
    uc_mem_write(ctx->uc, G_CB_STUB_B, stub_b, sizeof(stub_b));

    uint32_t pa = G_CB_STUB_A, pb = G_CB_STUB_B;
    uc_mem_write(ctx->uc, G_MIXER_CB_A, &pa, 4);
    uc_mem_write(ctx->uc, G_MIXER_CB_B, &pb, 4);

    uc_hook h;
    uc_hook_add(ctx->uc, &h, UC_HOOK_CODE, (void *)guest_cb_a_hook, NULL,
                G_CB_STUB_A, G_CB_STUB_A);
}

static uint32_t host_ptr_to_guest_sample(const struct MixerSample *s) {
    if (!s) return 0;
    for (int i = 0; i < 4; ++i)
        if (s == &c_samples[i])
            return G_SAMPLES + (uint32_t)i * (uint32_t)sizeof(struct MixerSample32);
    return 0;
}

static uint32_t host_ptr_to_guest_pos(const unsigned char *p) {
    if (!p) return 0;
    for (int i = 0; i < 4; ++i)
        if (p >= c_sample_pool[i] && p <= c_sample_pool[i] + 256)
            return G_SAMPLE_POOL + (uint32_t)i * 256u + (uint32_t)(p - c_sample_pool[i]);
    return 0;
}

static int run_case(x86_ctx_t *ctx, const char *label, unsigned frames,
                    int n_calls) {
    /* Sync current host state to guest */
    uint32_t rate_step = 0x56220000u / sound_rate;
    soft_rate_step = rate_step;

    uc_mem_write(ctx->uc, G_SOUND_RATE, &sound_rate, 2);
    uc_mem_write(ctx->uc, G_MIXER_TICK_PERIOD, &mixer_tick_period, 2);
    uc_mem_write(ctx->uc, G_MIXER_CHANNEL_COUNT, &mixer_channel_count, 4);
    uc_mem_write(ctx->uc, sym_soft_rate_step, &soft_rate_step, 4);
    uc_mem_write(ctx->uc, sym_soft_interp, &soft_interpolation_enabled, 1);
    uc_mem_write(ctx->uc, sym_soft_flag_a, &soft_flag_a, 1);
    uc_mem_write(ctx->uc, sym_soft_flag_b, &soft_flag_b, 1);
    uc_mem_write(ctx->uc, sym_soft_flag_c, &soft_flag_c, 1);
    uc_mem_write(ctx->uc, sym_soft_tick_acc, &soft_tick_accumulator, 4);

    uint32_t g_smp[32], g_ha[32];
    for (int i = 0; i < 32; ++i) {
        g_smp[i] = host_ptr_to_guest_sample(mixer_channel_sample[i]);
        g_ha[i]  = host_ptr_to_guest_pos(soft_history_a[i]);
    }
    uc_mem_write(ctx->uc, G_MIXER_SAMPLE_IDS, mixer_sample_ids, sizeof(mixer_sample_ids));
    uc_mem_write(ctx->uc, G_MIXER_CHANNEL_MODE, mixer_channel_mode, sizeof(mixer_channel_mode));
    uc_mem_write(ctx->uc, G_MIXER_CHANNEL_PITCH, mixer_channel_pitch, sizeof(mixer_channel_pitch));
    uc_mem_write(ctx->uc, G_MIXER_CHANNEL_VOL, mixer_channel_volume, sizeof(mixer_channel_volume));
    uc_mem_write(ctx->uc, G_MIXER_CHANNEL_GAIN, mixer_channel_gain, sizeof(mixer_channel_gain));
    uc_mem_write(ctx->uc, G_MIXER_CHANNEL_PAN, mixer_channel_pan, sizeof(mixer_channel_pan));
    uc_mem_write(ctx->uc, G_MIXER_CHANNEL_FLAGS, mixer_channel_flags, sizeof(mixer_channel_flags));
    uc_mem_write(ctx->uc, G_MIXER_CHANNEL_SMP, g_smp, sizeof(g_smp));
    uc_mem_write(ctx->uc, sym_soft_hist_a, g_ha, sizeof(g_ha));
    uc_mem_write(ctx->uc, sym_soft_hist_b, soft_history_b, sizeof(soft_history_b));
    uc_mem_write(ctx->uc, sym_soft_hist_flags, soft_history_flags, sizeof(soft_history_flags));

    /* Clear work buffers on both sides */
    memset(soft_work_a, 0, 0x1e00);
    uc_mem_write(ctx->uc, G_WORK_A, soft_work_a, 0x1e00);

    uint32_t zero2[2] = {0, 0};
    uc_mem_write(ctx->uc, G_CB_COUNTER, zero2, sizeof(zero2));
    c_cb_count_a = 0;
    c_cb_count_b = 0;
    mixer_callback_a = c_callback_a;
    mixer_callback_b = c_callback_b;

    size_t out_a_bytes, out_b_bytes = 0;
    if (soft_flag_c) {
        out_a_bytes = frames * 2;
        out_b_bytes = frames * 2;
    } else if (!soft_flag_a) {
        out_a_bytes = frames * (soft_flag_b ? 2u : 1u);
    } else {
        out_a_bytes = frames * (soft_flag_b ? 4u : 2u);
    }

    for (int call = 0; call < n_calls; ++call) {
        memset(c_out_a, 0xaa, sizeof(c_out_a));
        memset(c_out_b, 0xbb, sizeof(c_out_b));
        uc_mem_write(ctx->uc, G_OUT_A, c_out_a, sizeof(c_out_a));
        uc_mem_write(ctx->uc, G_OUT_B, c_out_b, sizeof(c_out_b));

        render_software_mixer(frames, c_out_a, c_out_b);

        x86_regs_t r = {0};
        r.eax = frames;
        r.edi = G_OUT_A;
        r.edx = G_OUT_B;
        x86_call_func(ctx, sym_render, &r, NULL, 0);

        uc_mem_read(ctx->uc, G_OUT_A, asm_out_a, sizeof(asm_out_a));
        uc_mem_read(ctx->uc, G_OUT_B, asm_out_b, sizeof(asm_out_b));

        if (memcmp(c_out_a, asm_out_a, out_a_bytes) != 0) {
            for (size_t i = 0; i < out_a_bytes; ++i) {
                if (c_out_a[i] != asm_out_a[i]) {
                    fprintf(stderr, "FAIL [%s] call=%d out_a[%zu]: C=0x%02x ASM=0x%02x\n",
                            label, call, i, c_out_a[i], asm_out_a[i]);
                    return 0;
                }
            }
        }
        if (out_b_bytes && memcmp(c_out_b, asm_out_b, out_b_bytes) != 0) {
            for (size_t i = 0; i < out_b_bytes; ++i) {
                if (c_out_b[i] != asm_out_b[i]) {
                    fprintf(stderr, "FAIL [%s] call=%d out_b[%zu]: C=0x%02x ASM=0x%02x\n",
                            label, call, i, c_out_b[i], asm_out_b[i]);
                    return 0;
                }
            }
        }

        /* Compare post-call mixer state */
        uint32_t g_acc = 0, g_cb[2] = {0, 0};
        uint32_t g_hb[32];
        uint8_t g_hf[32], g_cf[32];
        uint16_t g_sids[32];
        uc_mem_read(ctx->uc, sym_soft_tick_acc, &g_acc, 4);
        uc_mem_read(ctx->uc, G_CB_COUNTER, g_cb, 8);
        uc_mem_read(ctx->uc, sym_soft_hist_a, g_ha, sizeof(g_ha));
        uc_mem_read(ctx->uc, sym_soft_hist_b, g_hb, sizeof(g_hb));
        uc_mem_read(ctx->uc, sym_soft_hist_flags, g_hf, sizeof(g_hf));
        uc_mem_read(ctx->uc, G_MIXER_CHANNEL_FLAGS, g_cf, sizeof(g_cf));
        uc_mem_read(ctx->uc, G_MIXER_SAMPLE_IDS, g_sids, sizeof(g_sids));
        uc_mem_read(ctx->uc, G_MIXER_CHANNEL_SMP, g_smp, sizeof(g_smp));

        if (g_acc != soft_tick_accumulator) {
            fprintf(stderr, "FAIL [%s] call=%d tick_acc: C=0x%08x ASM=0x%08x\n",
                    label, call, soft_tick_accumulator, g_acc);
            return 0;
        }
        if (g_cb[0] != c_cb_count_a || g_cb[1] != c_cb_count_b) {
            fprintf(stderr, "FAIL [%s] call=%d callbacks: C=(%u,%u) ASM=(%u,%u)\n",
                    label, call, c_cb_count_a, c_cb_count_b, g_cb[0], g_cb[1]);
            return 0;
        }
        for (uint32_t ch = 0; ch <= mixer_channel_count; ++ch) {
            uint32_t exp_ha = host_ptr_to_guest_pos(soft_history_a[ch]);
            uint32_t exp_smp = host_ptr_to_guest_sample(mixer_channel_sample[ch]);
            if (g_ha[ch] != exp_ha || g_hb[ch] != soft_history_b[ch] ||
                g_hf[ch] != soft_history_flags[ch] || g_cf[ch] != mixer_channel_flags[ch] ||
                g_sids[ch] != mixer_sample_ids[ch] || g_smp[ch] != exp_smp) {
                fprintf(stderr, "FAIL [%s] call=%d ch=%u state mismatch:\n"
                        "  ha: C=0x%08x ASM=0x%08x  hb: C=0x%08x ASM=0x%08x\n"
                        "  hf: C=%u ASM=%u  cf: C=%u ASM=%u  sid: C=%u ASM=%u  smp: C=0x%x ASM=0x%x\n",
                        label, call, ch, exp_ha, g_ha[ch], soft_history_b[ch], g_hb[ch],
                        soft_history_flags[ch], g_hf[ch], mixer_channel_flags[ch], g_cf[ch],
                        mixer_sample_ids[ch], g_sids[ch], exp_smp, g_smp[ch]);
                return 0;
            }
        }
    }
    return 1;
}

static void clear_channels(void) {
    memset(mixer_sample_ids, 0, sizeof(mixer_sample_ids));
    memset(mixer_channel_mode, 0, sizeof(mixer_channel_mode));
    memset(mixer_channel_pitch, 0, sizeof(mixer_channel_pitch));
    memset(mixer_channel_volume, 0, sizeof(mixer_channel_volume));
    memset(mixer_channel_gain, 0, sizeof(mixer_channel_gain));
    memset(mixer_channel_pan, 0, sizeof(mixer_channel_pan));
    memset(mixer_channel_flags, 1, sizeof(mixer_channel_flags));
    memset(mixer_channel_sample, 0, sizeof(mixer_channel_sample));
    memset(soft_history_a, 0, sizeof(soft_history_a));
    memset(soft_history_b, 0, sizeof(soft_history_b));
    memset(soft_history_flags, 0, sizeof(soft_history_flags));
    soft_tick_accumulator = 0;
}

int main(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);

    char ld_flags[2048];
    snprintf(ld_flags, sizeof(ld_flags),
        "--defsym _mixer_callback_a=0x%x "
        "--defsym _mixer_callback_b=0x%x "
        "--defsym _mixer_tick_period=0x%x "
        "--defsym _sound_rate=0x%x "
        "--defsym _mixer_channel_count=0x%x "
        "--defsym _mixer_samples=0x%x "
        "--defsym _soft_gain=0x%x "
        "--defsym _mixer_sample_ids=0x%x "
        "--defsym _mixer_channel_mode=0x%x "
        "--defsym _mixer_channel_pitch=0x%x "
        "--defsym _mixer_channel_volume=0x%x "
        "--defsym _mixer_channel_gain=0x%x "
        "--defsym _mixer_channel_pan=0x%x "
        "--defsym _mixer_channel_flags=0x%x "
        "--defsym _mixer_channel_sample=0x%x",
        G_MIXER_CB_A, G_MIXER_CB_B, G_MIXER_TICK_PERIOD, G_SOUND_RATE,
        G_MIXER_CHANNEL_COUNT, G_MIXER_SAMPLES, G_SOFT_GAIN,
        G_MIXER_SAMPLE_IDS, G_MIXER_CHANNEL_MODE, G_MIXER_CHANNEL_PITCH,
        G_MIXER_CHANNEL_VOL, G_MIXER_CHANNEL_GAIN, G_MIXER_CHANNEL_PAN,
        G_MIXER_CHANNEL_FLAGS, G_MIXER_CHANNEL_SMP);

    x86_load_asm(&ctx, "src/softmix.s", "-Isrc", ld_flags);

    sym_render           = x86_sym("render_software_mixer_");
    sym_reset            = x86_sym("reset_software_mixer_");
    sym_vol_patch_slots  = x86_sym("_soft_volume_patch_slots");
    sym_round_patch_slots= x86_sym("_soft_round_patch_slots");
    sym_soft_rate_step   = x86_sym("_soft_rate_step");
    sym_soft_work_a      = x86_sym("_soft_work_a");
    sym_soft_work_b      = x86_sym("_soft_work_b");
    sym_soft_volume_table= x86_sym("_soft_volume_table");
    sym_soft_clip_table  = x86_sym("_soft_clip_table");
    sym_soft_round_table = x86_sym("_soft_round_table");
    sym_soft_interp      = x86_sym("_soft_interpolation_enabled");
    sym_soft_flag_a      = x86_sym("_soft_flag_a");
    sym_soft_flag_b      = x86_sym("_soft_flag_b");
    sym_soft_flag_c      = x86_sym("_soft_flag_c");
    sym_soft_tick_acc    = x86_sym("_soft_tick_accumulator");
    sym_soft_hist_a      = x86_sym("_soft_history_a");
    sym_soft_hist_b      = x86_sym("_soft_history_b");
    sym_soft_hist_flags  = x86_sym("_soft_history_flags");

    int32_t gain = 0x10000;
    init_tables_host(gain);
    init_samples();
    sync_samples_to_guest(&ctx);
    init_guest_callbacks(&ctx);

    /* Upload volume/clip/round tables + pointers, and apply SMC patch slots
       just as build_software_mixer_tables_ does! */
    uint32_t p_vol = G_VOL_TABLE, p_clip = G_CLIP_TABLE, p_round = G_ROUND_TABLE;
    uint32_t p_wa = G_WORK_A, p_wb = G_WORK_B;
    uc_mem_write(ctx.uc, sym_soft_volume_table, &p_vol, 4);
    uc_mem_write(ctx.uc, sym_soft_clip_table, &p_clip, 4);
    uc_mem_write(ctx.uc, sym_soft_round_table, &p_round, 4);
    uc_mem_write(ctx.uc, sym_soft_work_a, &p_wa, 4);
    uc_mem_write(ctx.uc, sym_soft_work_b, &p_wb, 4);
    uc_mem_write(ctx.uc, G_SOFT_GAIN, &gain, 4);
    uc_mem_write(ctx.uc, G_VOL_TABLE, c_vol_buf, sizeof(c_vol_buf));
    uc_mem_write(ctx.uc, G_ROUND_TABLE, c_round_buf, sizeof(c_round_buf));

    for (uint32_t addr = sym_vol_patch_slots; ; addr += 4) {
        uint32_t slot = 0;
        uc_mem_read(ctx.uc, addr, &slot, 4);
        if (!slot) break;
        uc_mem_write(ctx.uc, slot, &p_vol, 4);
    }
    uint32_t p_round_mid = G_ROUND_TABLE + 0x1fe0u;
    for (uint32_t addr = sym_round_patch_slots; ; addr += 4) {
        uint32_t slot = 0;
        uc_mem_read(ctx.uc, addr, &slot, 4);
        if (!slot) break;
        uc_mem_write(ctx.uc, slot, &p_round_mid, 4);
    }

    int passed = 0, total = 0;

    /* 1. All 16 pan values x both interpolation modes x all 5 output formats */
    const uint8_t fmts[5][3] = {
        {0, 0, 0}, /* mono 8 */
        {0, 1, 0}, /* mono 16 */
        {1, 0, 0}, /* stereo 8 */
        {1, 1, 0}, /* stereo 16 */
        {1, 1, 1}, /* planar 16 */
    };
    const char *fmt_names[5] = { "mono8", "mono16", "stereo8", "stereo16", "planar16" };

    for (int f = 0; f < 5; ++f) {
        for (int interp = 0; interp < 2; ++interp) {
            for (int pan = 0; pan < 16; ++pan) {
                clear_channels();
                sound_rate = 22050;
                mixer_tick_period = 250;
                mixer_channel_count = 0;
                soft_flag_a = fmts[f][0];
                soft_flag_b = fmts[f][1];
                soft_flag_c = fmts[f][2];
                soft_interpolation_enabled = (uint8_t)interp;

                mixer_sample_ids[0] = 2; /* forward loop */
                mixer_channel_pitch[0] = 0x13579;
                mixer_channel_volume[0] = 0x0c000;
                mixer_channel_gain[0] = 0x10000;
                mixer_channel_pan[0] = pan << 12;

                char lbl[64];
                snprintf(lbl, sizeof(lbl), "%s_interp%d_pan%d", fmt_names[f], interp, pan);
                ++total;
                if (!run_case(&ctx, lbl, 37, 2)) return 1;
                ++passed;
            }
        }
    }

    /* 2. All frame counts (unrolled 16-frame blocks + tails) */
    const unsigned frame_counts[] = { 1, 2, 7, 15, 16, 17, 31, 32, 33, 64, 127, 256, 400 };
    for (size_t fi = 0; fi < sizeof(frame_counts)/sizeof(frame_counts[0]); ++fi) {
        for (int f = 0; f < 5; ++f) {
            clear_channels();
            sound_rate = 22050;
            mixer_tick_period = 50; /* multiple ticks per buffer! */
            mixer_channel_count = 2;
            soft_flag_a = fmts[f][0];
            soft_flag_b = fmts[f][1];
            soft_flag_c = fmts[f][2];
            soft_interpolation_enabled = (fi & 1) ? 1 : 0;

            /* Ch 0: one-shot */
            mixer_sample_ids[0] = 1;
            mixer_channel_pitch[0] = 0x10000;
            mixer_channel_volume[0] = 0x10000;
            mixer_channel_gain[0] = 0x10000;
            mixer_channel_pan[0] = 0x2000;

            /* Ch 1: forward loop */
            mixer_sample_ids[1] = 2;
            mixer_channel_pitch[1] = 0x18000;
            mixer_channel_volume[1] = 0x0a000;
            mixer_channel_gain[1] = 0x10000;
            mixer_channel_pan[1] = 0x8000;

            /* Ch 2: ping-pong loop */
            mixer_sample_ids[2] = 3;
            mixer_channel_pitch[2] = 0x0d000;
            mixer_channel_volume[2] = 0x0e000;
            mixer_channel_gain[2] = 0x10000;
            mixer_channel_pan[2] = 0xd000;

            char lbl[64];
            snprintf(lbl, sizeof(lbl), "frames%u_%s", frame_counts[fi], fmt_names[f]);
            ++total;
            if (!run_case(&ctx, lbl, frame_counts[fi], 3)) return 1;
            ++passed;
        }
    }

    /* 3. Sample start offsets (mixer_channel_mode), stop (0xffff), zero volume,
          zero pitch, and clipping saturation */
    for (int f = 0; f < 5; ++f) {
        clear_channels();
        sound_rate = 11025;
        mixer_tick_period = 100;
        mixer_channel_count = 11;
        soft_flag_a = fmts[f][0];
        soft_flag_b = fmts[f][1];
        soft_flag_c = fmts[f][2];
        soft_interpolation_enabled = 1;

        /* Ch 0: one-shot past end -> immediate stop */
        mixer_sample_ids[0] = 1;
        mixer_channel_mode[0] = 100;
        mixer_channel_pitch[0] = 0x10000;
        mixer_channel_volume[0] = 0x10000;
        mixer_channel_gain[0] = 0x10000;
        mixer_channel_pan[0] = 0x8000;

        /* Ch 1: forward loop past end -> wraps modulo loop */
        mixer_sample_ids[1] = 2;
        mixer_channel_mode[1] = 75;
        mixer_channel_pitch[1] = 0x14000;
        mixer_channel_volume[1] = 0x10000;
        mixer_channel_gain[1] = 0x10000;
        mixer_channel_pan[1] = 0x4000;

        /* Ch 2: ping-pong past end */
        mixer_sample_ids[2] = 3;
        mixer_channel_mode[2] = 80;
        mixer_channel_pitch[2] = 0x12000;
        mixer_channel_volume[2] = 0x10000;
        mixer_channel_gain[2] = 0x10000;
        mixer_channel_pan[2] = 0xb000;

        /* Ch 3: explicit stop 0xffff */
        mixer_sample_ids[3] = 0xffff;
        mixer_channel_sample[3] = &c_samples[1];
        soft_history_a[3] = c_sample_pool[1] + 10;

        /* Ch 4: zero volume (skipped) */
        mixer_sample_ids[4] = 2;
        mixer_channel_pitch[4] = 0x10000;
        mixer_channel_volume[4] = 0;
        mixer_channel_gain[4] = 0x10000;

        /* Ch 5: zero pitch (step_fixed == 0) */
        mixer_sample_ids[5] = 1;
        mixer_channel_pitch[5] = 0;
        mixer_channel_volume[5] = 0x08000;
        mixer_channel_gain[5] = 0x10000;
        mixer_channel_pan[5] = 0x0000;

        /* Ch 6..11: 6 max-volume square waves to force positive + negative clipping! */
        for (int ch = 6; ch <= 11; ++ch) {
            mixer_sample_ids[ch] = 4;
            mixer_channel_pitch[ch] = 0x10000;
            mixer_channel_volume[ch] = 0x10000;
            mixer_channel_gain[ch] = 0x10000;
            mixer_channel_pan[ch] = (ch < 9) ? 0x0000 : 0xf000;
        }

        char lbl[64];
        snprintf(lbl, sizeof(lbl), "edge_clip_%s", fmt_names[f]);
        ++total;
        if (!run_case(&ctx, lbl, 95, 3)) return 1;
        ++passed;
    }

    /* 4. Ping-pong quot > span vs quot <= span, non-zero initial soft_history_b,
          and high-pitch fast ping-pong wrap */
    for (int f = 0; f < 5; ++f) {
        clear_channels();
        sound_rate = 22050;
        mixer_tick_period = 120;
        mixer_channel_count = 3;
        soft_flag_a = fmts[f][0];
        soft_flag_b = fmts[f][1];
        soft_flag_c = fmts[f][2];
        soft_interpolation_enabled = 1;

        /* Ch 0: ping-pong start offset hitting quot > span (.Lstop_channel_4, reflects backward) */
        mixer_sample_ids[0] = 3; /* loop_start=8, loop_end=48 (span=40, 2*span=80) */
        mixer_channel_mode[0] = 8 + 41 * 80 + 10; /* diff=3290 -> quot=41 > 40, rem=10, pos=loop_start+30 */
        mixer_channel_pitch[0] = 0x18000;
        mixer_channel_volume[0] = 0x0c000;
        mixer_channel_gain[0] = 0x10000;
        mixer_channel_pan[0] = 0x3000;

        /* Ch 1: ping-pong start offset hitting quot <= span (stays forward) */
        mixer_sample_ids[1] = 3;
        mixer_channel_mode[1] = 48 + 20; /* excess=20 -> quot=20 <= 40 */
        mixer_channel_pitch[1] = 0x18000;
        mixer_channel_volume[1] = 0x0c000;
        mixer_channel_gain[1] = 0x10000;
        mixer_channel_pan[1] = 0xc000;

        /* Ch 2: pre-active channel with non-zero fractional soft_history_b */
        mixer_sample_ids[2] = 0;
        mixer_channel_flags[2] = 0;
        mixer_channel_sample[2] = &c_samples[2];
        soft_history_a[2] = c_sample_pool[2] + 10;
        soft_history_b[2] = 0xdeadbeefU;
        mixer_channel_pitch[2] = 0x0f123;
        mixer_channel_volume[2] = 0x0e000;
        mixer_channel_gain[2] = 0x10000;
        mixer_channel_pan[2] = 0x8000;

        /* Ch 3: high-pitch ping-pong bouncing multiple times per buffer */
        mixer_sample_ids[3] = 3;
        mixer_channel_pitch[3] = 0x30000;
        mixer_channel_volume[3] = 0x09000;
        mixer_channel_gain[3] = 0x10000;
        mixer_channel_pan[3] = 0x6000;

        char lbl[64];
        snprintf(lbl, sizeof(lbl), "pingpong_frac_%s", fmt_names[f]);
        ++total;
        if (!run_case(&ctx, lbl, 64, 4)) return 1;
        ++passed;
    }

    /* 5. Dynamic mid-render callback mutation (triggers/mutes/stops channels mid-buffer) */
    dynamic_cb_mode = 1;
    for (int f = 0; f < 5; ++f) {
        clear_channels();
        sound_rate = 22050;
        mixer_tick_period = 200; /* ~110 frames/tick -> 4 ticks across 450 frames */
        mixer_channel_count = 3;
        soft_flag_a = fmts[f][0];
        soft_flag_b = fmts[f][1];
        soft_flag_c = fmts[f][2];
        soft_interpolation_enabled = 1;

        mixer_sample_ids[0] = 2;
        mixer_channel_pitch[0] = 0x12000;
        mixer_channel_volume[0] = 0x0c000;
        mixer_channel_gain[0] = 0x10000;
        mixer_channel_pan[0] = 0x4000;

        char lbl[64];
        snprintf(lbl, sizeof(lbl), "dynamic_cb_%s", fmt_names[f]);
        ++total;
        if (!run_case(&ctx, lbl, 150, 3)) return 1;
        ++passed;
    }
    dynamic_cb_mode = 0;

    printf("render_software_mixer: %d/%d cases matched bit-for-bit!\n", passed, total);
    x86_close(&ctx);
    return 0;
}

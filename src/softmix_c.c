/*
 * Portable C implementation of the software mixer render loop (src/softmix.s).
 */
#include <stddef.h>
#include <stdint.h>

#pragma pack(push, 1)
struct MixerSample {
    unsigned char *start;
    unsigned char *end;
    unsigned char *loop_start;
    unsigned char *loop_end;
    unsigned char flags;
};
#pragma pack(pop)

extern unsigned short sound_rate;
extern unsigned short mixer_tick_period;
extern unsigned mixer_channel_count;
extern struct MixerSample **mixer_samples;
extern void (*mixer_callback_a)(void);
extern void (*mixer_callback_b)(void);

extern unsigned short mixer_sample_ids[32];
extern int mixer_channel_mode[32];
extern int mixer_channel_pitch[32];
extern int mixer_channel_volume[32];
extern int mixer_channel_gain[32];
extern int mixer_channel_pan[32];
extern unsigned char mixer_channel_flags[32];
extern struct MixerSample *mixer_channel_sample[32];

extern unsigned soft_rate_step;
extern void *soft_work_a;
extern void *soft_work_b;
extern void *soft_volume_table;
extern unsigned char *soft_clip_table;
extern signed char *soft_round_table;
extern unsigned char soft_interpolation_enabled;
extern unsigned char soft_flag_a;
extern unsigned char soft_flag_b;
extern unsigned char soft_flag_c;

extern void *soft_output_a;
extern void *soft_output_b;
extern unsigned soft_requested_frames;
extern unsigned soft_remaining_frames;
extern unsigned soft_tick_accumulator;
extern unsigned soft_tick_frames;
extern unsigned soft_output_offset;
extern unsigned soft_volume_index_a;
extern unsigned soft_volume_index_b;
extern unsigned soft_step_whole;
extern unsigned soft_step_fraction;
extern unsigned soft_step_fixed;
extern unsigned soft_run_frames;

extern unsigned char *soft_history_a[32];
extern unsigned soft_history_b[32];
extern unsigned char soft_history_flags[32];

static const unsigned char soft_pan_curve[16] = {
    0xff, 0xf3, 0xe6, 0xd8, 0xc9, 0xb9, 0xa8, 0x96,
    0x96, 0x84, 0x71, 0x5d, 0x48, 0x32, 0x1b, 0x00
};

static int16_t clip_s16(int32_t value)
{
    if (value < -32768)
        return -32768;
    if (value > 32767)
        return 32767;
    return (int16_t)value;
}

static unsigned char fetch_sample(const unsigned char *pos, const unsigned char *end,
                                  uint32_t frac, int interpolated)
{
    if (!interpolated || pos + 1 >= end)
        return pos[0];
    int32_t diff = (int32_t)pos[1] - (int32_t)pos[0];
    int32_t idx = (int32_t)(((uint32_t)diff << 5) | (frac >> 27));
    return (unsigned char)((uint8_t)pos[0] + (uint8_t)soft_round_table[0x1fe0 + idx]);
}

void render_software_mixer(unsigned frames, void *output_a, void *output_b)
{
    const int32_t *vol_table = (const int32_t *)soft_volume_table;
    int32_t *work_a = (int32_t *)soft_work_a;
    int32_t *work_b = (int32_t *)soft_work_b;

    soft_output_a = output_a;
    soft_output_b = output_b;
    soft_requested_frames = frames;
    soft_remaining_frames = frames;
    soft_output_offset = 0;

    do {
        if ((soft_tick_accumulator >> 16) == 0U) {
            if (mixer_callback_a)
                mixer_callback_a();
            if (mixer_callback_b)
                mixer_callback_b();
            uint64_t num = ((uint64_t)(uint16_t)sound_rate *
                            (uint64_t)(uint16_t)mixer_tick_period) << 16;
            soft_tick_accumulator += (uint32_t)(num / 0x30d4U);
        }

        uint32_t tick_frames = (soft_tick_accumulator >> 16) & 0xffffU;
        if (tick_frames > soft_remaining_frames)
            tick_frames = soft_remaining_frames;
        uint16_t hi = (uint16_t)((soft_tick_accumulator >> 16) - (uint16_t)tick_frames);
        soft_tick_accumulator = (soft_tick_accumulator & 0xffffU) | ((uint32_t)hi << 16);
        soft_tick_frames = tick_frames;

        for (uint32_t ch = 0; ; ++ch) {
            uint16_t sid = mixer_sample_ids[ch];
            if (sid != 0U) {
                if (sid == 0xffffU) {
                    soft_history_a[ch] = NULL;
                    soft_history_b[ch] = 0U;
                    soft_history_flags[ch] = 0U;
                    mixer_channel_sample[ch] = NULL;
                    mixer_channel_flags[ch] = 1U;
                } else {
                    struct MixerSample *smp = mixer_samples[sid - 1U];
                    mixer_channel_sample[ch] = smp;
                    soft_history_flags[ch] = 0U;
                    unsigned char *pos = smp->start + mixer_channel_mode[ch];
                    unsigned char loop_mode = smp->flags & 3U;
                    int stopped = 0;

                    if (loop_mode == 0U) {
                        if (pos >= smp->end) {
                            soft_history_a[ch] = NULL;
                            soft_history_b[ch] = 0U;
                            soft_history_flags[ch] = 0U;
                            mixer_channel_sample[ch] = NULL;
                            mixer_channel_flags[ch] = 1U;
                            stopped = 1;
                        }
                    } else if (loop_mode == 1U) {
                        if (pos >= smp->end && pos > smp->loop_start) {
                            int32_t diff = (int32_t)(pos - smp->loop_start);
                            int32_t span = (int32_t)(smp->end - smp->loop_start);
                            pos = smp->loop_start + (diff % span);
                        }
                    } else {
                        if (pos >= smp->end && pos > smp->loop_start) {
                            int32_t diff = (int32_t)(pos - smp->loop_start);
                            int32_t span = (int32_t)(smp->end - smp->loop_start);
                            int32_t double_span = span << 1;
                            int32_t quot = diff / double_span;
                            int32_t rem = diff % double_span;
                            if ((uint32_t)quot > (uint32_t)span) {
                                soft_history_flags[ch] = 1U;
                                pos = smp->loop_start + (span - rem);
                            } else {
                                pos = smp->loop_start + rem;
                            }
                        }
                    }

                    if (!stopped) {
                        soft_history_a[ch] = pos;
                        soft_history_b[ch] = 0U;
                    }
                }
                mixer_sample_ids[ch] = 0U;
                mixer_channel_mode[ch] = 0;
            }

            struct MixerSample *smp = mixer_channel_sample[ch];
            if (smp != NULL) {
                int64_t vol_prod = (int64_t)(int32_t)mixer_channel_volume[ch] *
                                   (int64_t)(int32_t)mixer_channel_gain[ch];
                uint32_t vol_idx = (uint32_t)(((uint64_t)vol_prod >> 25) << 8);
                if (vol_idx != 0U) {
                    vol_idx = (vol_idx & 0xffff00ffU) |
                              ((((vol_idx >> 8) - 1U) & 0xffU) << 8);
                    soft_volume_index_a = vol_idx;

                    int32_t pitch = (int32_t)mixer_channel_pitch[ch];
                    if (pitch < 0)
                        pitch = 0;
                    int64_t step_prod = (int64_t)pitch *
                                        (int64_t)(int32_t)soft_rate_step;
                    uint32_t step_lo = (uint32_t)step_prod;
                    uint32_t step_hi = (uint32_t)((uint64_t)step_prod >> 32);
                    soft_step_whole = step_hi;
                    soft_step_fraction = step_lo & 0xffff0000U;
                    soft_step_fixed = (soft_step_fraction >> 16) | (step_hi << 16);

                    int mode = 0; /* 0 = mono_a, 1 = mono_b, 2 = center, 3 = stereo */
                    if ((soft_flag_a & 1U) != 0U) {
                        uint32_t pan_idx = (uint32_t)mixer_channel_pan[ch] >> 12;
                        if (pan_idx != 0U) {
                            uint8_t pan_al = (uint8_t)pan_idx;
                            if (pan_al >= 0xfU) {
                                mode = 1;
                            } else if (pan_al == 7U || pan_al == 8U) {
                                soft_volume_index_a =
                                    ((uint32_t)((int32_t)soft_volume_index_a * 0x96)) >> 8;
                                mode = 2;
                            } else {
                                uint32_t left_vol =
                                    ((uint32_t)((int32_t)soft_pan_curve[pan_idx] *
                                                (int32_t)soft_volume_index_a)) >> 8;
                                uint32_t right_idx = (pan_idx & ~0xffU) |
                                    (uint8_t)((uint8_t)(-(int8_t)pan_al) + 0x10U);
                                uint32_t right_vol =
                                    ((uint32_t)((int32_t)soft_pan_curve[right_idx] *
                                                (int32_t)soft_volume_index_a)) >> 8;
                                soft_volume_index_a = left_vol;
                                soft_volume_index_b = right_vol;
                                mode = 3;
                            }
                        }
                    }

                    int32_t *dst_a = (mode == 1)
                        ? (work_b + soft_output_offset)
                        : (work_a + soft_output_offset);
                    int32_t *dst_b = work_b + soft_output_offset;
                    uint32_t remaining_tick = soft_tick_frames;
                    int interp = (soft_interpolation_enabled != 0U);

                    if (smp->start == NULL || smp->end <= smp->start) {
                        soft_history_a[ch] = NULL;
                        soft_history_b[ch] = 0U;
                        mixer_channel_sample[ch] = NULL;
                        mixer_channel_flags[ch] = 1U;
                    } else for (;;) {
                        int32_t dist;
                        if (soft_history_flags[ch] != 0U)
                            dist = (int32_t)(soft_history_a[ch] - smp->loop_start);
                        else
                            dist = (int32_t)(smp->end - soft_history_a[ch]);
                        if (dist < 0)
                            dist = 0;

                        uint32_t run;
                        if (soft_step_fixed == 0U) {
                            run = remaining_tick;
                        } else {
                            uint16_t frac_lo = (uint16_t)(soft_history_b[ch] & 0xffffU);
                            if (soft_history_flags[ch] == 0U)
                                frac_lo = (uint16_t)(0U - frac_lo);
                            uint64_t dist64 = ((uint64_t)(uint32_t)dist << 16) | frac_lo;
                            run = (uint32_t)(dist64 / soft_step_fixed) + 1U;
                            if (run > remaining_tick)
                                run = remaining_tick;
                        }
                        soft_run_frames = run;
                        remaining_tick -= run;

                        unsigned char *pos = soft_history_a[ch];
                        uint32_t frac = soft_history_b[ch];
                        uint32_t step_f = soft_step_fraction;
                        int32_t step_w = (int32_t)soft_step_whole;
                        if (soft_history_flags[ch] != 0U) {
                            uint64_t neg = -(((uint64_t)(uint32_t)step_w << 32) | step_f);
                            step_f = (uint32_t)neg;
                            step_w = (int32_t)(neg >> 32);
                        }

                        uint32_t vol_a_hi = interp
                            ? (soft_volume_index_a & 0xff00U)
                            : (soft_volume_index_a & ~0xffU);
                        uint32_t vol_b_hi = soft_volume_index_b & ~0xffU;

                        int hit_boundary = 0;
                        while (run > 0U) {
                            if (pos < smp->start || pos >= smp->end) {
                                hit_boundary = 1;
                                remaining_tick += run;
                                break;
                            }
                            unsigned char s = fetch_sample(pos, smp->end, frac, interp);
                            uint32_t old_frac = frac;
                            frac += step_f;
                            int32_t carry = (frac < old_frac) ? 1 : 0;
                            pos += step_w + carry;

                            int32_t va = vol_table[vol_a_hi | s];
                            if (mode <= 1) {
                                *dst_a++ += va;
                            } else if (mode == 2) {
                                *dst_a++ += va;
                                *dst_b++ += va;
                            } else {
                                int32_t vb = vol_table[vol_b_hi | s];
                                *dst_a++ += va;
                                *dst_b++ += vb;
                            }
                            --run;
                        }

                        soft_history_b[ch] = frac;
                        soft_history_a[ch] = pos;

                        if (!hit_boundary && remaining_tick == 0U)
                            break;

                        if ((smp->flags & 3U) == 0U) {
                            soft_history_a[ch] = NULL;
                            soft_history_b[ch] = 0U;
                            mixer_channel_sample[ch] = NULL;
                            mixer_channel_flags[ch] = 1U;
                            break;
                        } else if ((smp->flags & 2U) == 0U) {
                            unsigned char *loop_end = (smp->loop_end <= smp->end)
                                ? smp->loop_end : smp->end;
                            ptrdiff_t loop_span = loop_end - smp->loop_start;
                            if (loop_span <= 0 || smp->loop_start < smp->start ||
                                smp->loop_start >= smp->end) {
                                soft_history_a[ch] = NULL;
                                soft_history_b[ch] = 0U;
                                mixer_channel_sample[ch] = NULL;
                                mixer_channel_flags[ch] = 1U;
                                break;
                            }
                            ptrdiff_t over = pos - smp->loop_start;
                            if (over < 0)
                                over = 0;
                            soft_history_a[ch] = smp->loop_start + (over % loop_span);
                        } else {
                            unsigned char *loop_end = (smp->loop_end <= smp->end)
                                ? smp->loop_end : smp->end;
                            if (loop_end <= smp->loop_start ||
                                smp->loop_start < smp->start ||
                                smp->loop_start >= smp->end) {
                                soft_history_a[ch] = NULL;
                                soft_history_b[ch] = 0U;
                                mixer_channel_sample[ch] = NULL;
                                mixer_channel_flags[ch] = 1U;
                                break;
                            }
                            unsigned char *boundary = (soft_history_flags[ch] == 0U)
                                ? loop_end : smp->loop_start;
                            int32_t d = (int32_t)(pos - boundary);
                            uint32_t new_b = (~soft_history_b[ch]) + 1U;
                            uint32_t carry = (new_b == 0U) ? 1U : 0U;
                            int32_t new_d = (int32_t)((~((uint32_t)d)) + 1U + carry);
                            unsigned char *next_pos = boundary + new_d;
                            if (next_pos < smp->loop_start)
                                next_pos = smp->loop_start;
                            else if (next_pos >= loop_end)
                                next_pos = loop_end - 1;
                            soft_history_b[ch] = new_b;
                            soft_history_a[ch] = next_pos;
                            soft_history_flags[ch] ^= 1U;
                        }
                    }
                }
            }

            if (ch >= mixer_channel_count)
                break;
        }

        soft_output_offset += soft_tick_frames;
        soft_remaining_frames -= soft_tick_frames;
    } while (soft_remaining_frames != 0U);

    uint32_t n = soft_requested_frames;
    if (soft_flag_c != 0U) {
        int16_t *oa = (int16_t *)soft_output_a;
        int16_t *ob = (int16_t *)soft_output_b;
        for (uint32_t i = 0; i < n; ++i) {
            int32_t a = work_a[i];
            int32_t b = work_b[i];
            work_a[i] = 0;
            work_b[i] = 0;
            oa[i] = clip_s16(a);
            ob[i] = clip_s16(b);
        }
    } else if (soft_flag_a == 0U) {
        if (soft_flag_b == 0U) {
            unsigned char *oa = (unsigned char *)soft_output_a;
            for (uint32_t i = 0; i < n; ++i) {
                int16_t hi = (int16_t)(work_a[i] >> 16);
                work_a[i] = 0;
                oa[i] = soft_clip_table[hi];
            }
        } else {
            int16_t *oa = (int16_t *)soft_output_a;
            for (uint32_t i = 0; i < n; ++i) {
                int32_t a = work_a[i];
                work_a[i] = 0;
                oa[i] = clip_s16(a);
            }
        }
    } else if (soft_flag_b == 0U) {
        unsigned char *oa = (unsigned char *)soft_output_a;
        for (uint32_t i = 0; i < n; ++i) {
            int16_t hi_a = (int16_t)(work_a[i] >> 16);
            int16_t hi_b = (int16_t)(work_b[i] >> 16);
            work_a[i] = 0;
            work_b[i] = 0;
            oa[i * 2U + 0U] = soft_clip_table[hi_b];
            oa[i * 2U + 1U] = soft_clip_table[hi_a];
        }
    } else {
        int16_t *oa = (int16_t *)soft_output_a;
        for (uint32_t i = 0; i < n; ++i) {
            int32_t a = work_a[i];
            int32_t b = work_b[i];
            work_a[i] = 0;
            work_b[i] = 0;
            oa[i * 2U + 0U] = clip_s16(b);
            oa[i * 2U + 1U] = clip_s16(a);
        }
    }
}

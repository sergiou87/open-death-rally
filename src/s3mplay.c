#include <stdlib.h>

#include "music.h"
#include "soundcfg.h"

#ifdef __WATCOMC__
unsigned scale_s3m_rate(unsigned short period, int speed);

#pragma aux scale_s3m_rate = \
    "xor eax,eax" \
    "or ebx,ebx" \
    "jz rate_done" \
    "mov eax,6d3bh" \
    "imul ecx" \
    "shld edx,eax,13" \
    "shl eax,13" \
    "imul ebx,5780h" \
    "idiv ebx" \
    "shr eax,1" \
    "adc eax,0" \
    "rate_done:" \
    parm [ebx] [ecx] value [eax] modify [ebx edx];
#else
#include <stdint.h>

static unsigned scale_s3m_rate(unsigned short period, int speed)
{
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
#endif

extern volatile unsigned char s3m_row_triggered;
extern unsigned char s3m_paused_flag;
extern unsigned char s3m_active_channels;
extern int s3m_wave_delta;
extern unsigned char s3m_param;
extern unsigned char s3m_effect;
extern unsigned short s3m_inst;
extern unsigned char s3m_vol;
extern unsigned char s3m_note;
extern unsigned char s3m_ch;
extern unsigned char s3m_pack;
extern unsigned short s3m_porta_speed[16];
extern unsigned char *s3m_pat_ptr;

extern volatile int s3m_stat_s0;
extern volatile int s3m_stat_s1;
extern volatile int s3m_stat_sa;
extern int s3m_stat_sf;
extern int s3m_stat_unknown;

extern unsigned char s3m_pat_end;
extern unsigned char s3m_loop_jump;
extern unsigned char s3m_tick_rem;
extern unsigned char s3m_break_row;
extern unsigned char s3m_pat_delay;
extern unsigned short s3m_ch_inst[16];
extern unsigned short s3m_ch_period[16];
extern unsigned char s3m_ch_vol[16];
extern unsigned char s3m_ch_eff[16];
extern unsigned char s3m_ch_param[16];
extern unsigned char s3m_ch_wave_pos[16];
extern unsigned char s3m_ch_wave_param[16];
extern unsigned char s3m_ch_waveform[16];
extern int s3m_finetune_override_packed;
extern unsigned short s3m_finetune_override;
extern unsigned char s3m_ch_delay_cnt[16];
extern unsigned char s3m_ch_arp_note[16];
extern unsigned short s3m_ch_aux1[16];
extern unsigned short s3m_ch_aux2[16];
extern unsigned short s3m_ch_porta_dst[16];
extern unsigned char s3m_ch_tremor_on[16];
extern unsigned char s3m_ch_tremor_off[16];
extern unsigned char s3m_loop_row;
extern unsigned char s3m_loop_count;
extern unsigned char s3m_loop_active;

unsigned char s3m_pin_bl(unsigned char x);
#pragma aux s3m_pin_bl = "" parm nomemory [bl] value [bl] modify nomemory exact [];
void update_s3m_music(void)
{
    if (music_paused)
        return;

    if (s3m_start_pending) {
        s3m_current_order = 0;
        s3m_loop_jump = 0;
        s3m_pat_end = s3m_pin_bl(1);
        s3m_current_row = 0;
        s3m_tick_rem = 0;
        s3m_pat_delay = 1;
        s3m_break_row = 0;
        s3m_loop_row = 0;
        s3m_loop_count = 0;
        s3m_loop_active = 0;
        s3m_finetune_override = 0;
        for (s3m_ch = 0; s3m_ch != 16; ++s3m_ch) {
            s3m_ch_inst[s3m_ch] = 0;
            s3m_ch_period[s3m_ch] = 0;
            s3m_ch_vol[s3m_ch] = 0;
            s3m_ch_eff[s3m_ch] = 0;
            s3m_ch_param[s3m_ch] = 0;
            s3m_ch_wave_pos[s3m_ch] = 0;
            s3m_ch_wave_param[s3m_ch] = 0;
            s3m_ch_waveform[s3m_ch] = 0;
            s3m_ch_delay_cnt[s3m_ch] = 0;
            s3m_ch_arp_note[s3m_ch] = 0;
            s3m_ch_aux1[s3m_ch] = 0;
            s3m_ch_aux2[s3m_ch] = 0;
            s3m_ch_porta_dst[s3m_ch] = 0;
            s3m_porta_speed[s3m_ch] = 0;
            s3m_ch_tremor_on[s3m_ch] = 0;
            s3m_ch_tremor_off[s3m_ch] = 0;
        }
        reset_mixer_channels();
        s3m_start_pending = 0;
    }

    if (s3m_position_request != (unsigned)-1) {
        s3m_current_order = (unsigned char)(((int)s3m_position_request >> 8) & 0xff);
        s3m_break_row = (unsigned char)s3m_position_request;
        if (s3m_break_row > 63)
            s3m_break_row = 63;
        s3m_pat_end = 1;
        s3m_loop_jump = 0;
        s3m_position_request = (unsigned)-1;
    }

    if (!s3m_tick_rem && !s3m_paused_flag) {
        s3m_row_triggered = 1;
        if (s3m_pat_end == 1) {
            order_retry:
                if (!s3m_loop_jump &&
                    (s3m_current_order >= s3m_order_count || s3m_orders[s3m_current_order] == 0xff)) {
                    s3m_current_order = 0;
                    s3m_active_channels = sound_sample_context ? (*(volatile int *)&sound_state_flags >> 24) : 16;
                    for (s3m_ch = 0; s3m_ch < s3m_active_channels; ++s3m_ch) {
                        s3m_ch_inst[s3m_ch] = 0;
                        s3m_ch_period[s3m_ch] = 0;
                        s3m_ch_vol[s3m_ch] = 0;
                        s3m_ch_eff[s3m_ch] = 0;
                        s3m_ch_param[s3m_ch] = 0;
                        s3m_ch_wave_pos[s3m_ch] = 0;
                        s3m_ch_wave_param[s3m_ch] = 0;
                        s3m_ch_waveform[s3m_ch] = 0;
                        s3m_ch_delay_cnt[s3m_ch] = 0;
                        s3m_ch_arp_note[s3m_ch] = 0;
                        s3m_ch_aux1[s3m_ch] = 0;
                        s3m_ch_aux2[s3m_ch] = 0;
                        s3m_ch_porta_dst[s3m_ch] = 0;
                        s3m_porta_speed[s3m_ch] = 0;
                        s3m_ch_tremor_on[s3m_ch] = 0;
                        s3m_ch_tremor_off[s3m_ch] = 0;
                        mixer_sample_ids[s3m_ch] = 0xffff;
                        mixer_channel_mode[s3m_ch] = 0;
                        mixer_channel_pitch[s3m_ch] = 0;
                        mixer_channel_volume[s3m_ch] = 0;
                    }
                    s3m_loop_row = 0;
                    s3m_loop_count = 0;
                    s3m_loop_active = 0;
                    s3m_finetune_override = 0;
                }
                if (!s3m_loop_jump) {
                    if (s3m_orders[s3m_current_order] == 0xfe) {
                        s3m_current_order++;
                        goto order_retry;
                    }
                } else {
                    s3m_current_order--;
                    s3m_loop_jump = 0;
                }
            s3m_pat_ptr = s3m_patterns[s3m_orders[s3m_current_order++]];
            s3m_current_row = 0;
            s3m_pat_end = 0;
            while (s3m_break_row > 0) {
                while ((s3m_pack = *s3m_pat_ptr++) != 0) {
                    if (s3m_pack & 0x20) s3m_pat_ptr += 2;
                    if (s3m_pack & 0x40) s3m_pat_ptr += 1;
                    if (s3m_pack & 0x80) s3m_pat_ptr += 2;
                }
                --s3m_break_row;
                s3m_current_row++;
            }
        }

        for (s3m_ch = 0; s3m_ch != 16; ++s3m_ch)
            s3m_ch_eff[s3m_ch] = 0;

        while ((s3m_pack = *s3m_pat_ptr++) != 0) {
            s3m_ch = s3m_channel_map[s3m_pack & 0x1f];
            s3m_note = 0;
            s3m_inst = 0;
            if (s3m_ch == 0xff) {
                if (s3m_pack & 0x20) s3m_pat_ptr += 2;
                if (s3m_pack & 0x40) s3m_pat_ptr += 1;
                if (s3m_pack & 0x80) s3m_pat_ptr += 2;
                s3m_pack = 0;
            }
            if (s3m_pack & 0x20) {
                s3m_note = *s3m_pat_ptr++;
                if (s3m_note == 0xfe)
                    mixer_sample_ids[s3m_ch] = 0xffff;
                if ((int)(s3m_inst = *s3m_pat_ptr++) > (*(int *)&effects_sample_count >> 16))
                    s3m_inst = 0;
            }
            if (s3m_pack & 0x40)
                s3m_vol = *s3m_pat_ptr++;
            if (s3m_pack & 0x80) {
                s3m_effect = *s3m_pat_ptr++;
                s3m_param = *s3m_pat_ptr++;
                switch (s3m_effect) {
                case 7:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    if (s3m_note) {
                        if (!s3m_inst && !s3m_ch_inst[s3m_ch]) {
                            s3m_effect = 0;
                            s3m_param = 0;
                            s3m_pack &= ~0x20;
                        } else {
                            s3m_ch_porta_dst[s3m_ch] =
                                (unsigned short)((int)s3m_base_periods[s3m_note & 0x0f] >> (s3m_note >> 4));
                            s3m_note = 0;
                            if (!s3m_inst)
                                s3m_pack &= ~0x20;
                        }
                    } else if (!s3m_ch_porta_dst[s3m_ch]) {
                        s3m_effect = 0;
                        s3m_param = 0;
                    }
                    break;
                case 19:
                    if ((s3m_param >> 4) == 0x0d) {
                        s3m_ch_delay_cnt[s3m_ch] = s3m_param & 0x0f;
                        if ((s3m_ch_delay_cnt[s3m_ch] != 0) != 0)
                            s3m_ch_delay_cnt[s3m_ch] = 15;
                        s3m_ch_aux1[s3m_ch] = (unsigned short)(((int)s3m_pack << 8) + s3m_vol);
                        s3m_ch_aux2[s3m_ch] = (unsigned short)(((int)s3m_note << 8) + s3m_inst);
                        s3m_pack &= ~0x60;
                    }
                    break;
                }
            }
            if (s3m_pack & 0x20) {
                if (!s3m_inst) {
                    if ((int)(s3m_inst = s3m_ch_inst[s3m_ch]) > (*(int *)&effects_sample_count >> 16)) {
                        s3m_inst = 0;
                        s3m_note = 0;
                        s3m_pack &= ~0x20;
                    } else if (s3m_note == 0xff || !s3m_note) {
                        s3m_ch_vol[s3m_ch] = s3m_instrument_volumes[s3m_inst];
                    }
                } else {
                    s3m_ch_inst[s3m_ch] = s3m_inst;
                    s3m_ch_vol[s3m_ch] = s3m_instrument_volumes[s3m_inst];
                }
                if (s3m_note != 0xff && s3m_note) {
                    s3m_ch_period[s3m_ch] =
                        (unsigned short)((int)s3m_base_periods[s3m_note & 0x0f] >> (s3m_note >> 4));
                    mixer_sample_ids[s3m_ch] = s3m_inst;
                }
            }
            if (s3m_pack & 0x40)
                s3m_ch_vol[s3m_ch] = s3m_vol;
            if (s3m_pack & 0x80) {
                switch (s3m_effect) {
                case 1:
                    s3m_speed = s3m_param;
                    mixer_tick_period = (unsigned short)(31250 / s3m_tempo);
                    s3m_effect = 0;
                    s3m_param = 0;
                    break;
                case 2:
                    s3m_current_order = s3m_param;
                    s3m_pat_end = 1;
                    s3m_effect = 0;
                    s3m_param = 0;
                    break;
                case 3:
                    s3m_pat_end = 1;
                    if ((s3m_param & 0x0f) > 9)
                        s3m_param += 6;
                    s3m_param = (unsigned char)((s3m_param >> 4) * 10 + (s3m_param & 0x0f));
                    if (s3m_param > 63)
                        s3m_param = 63;
                    s3m_break_row = s3m_param;
                    s3m_effect = 0;
                    s3m_param = 0;
                    break;
                case 4:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    if ((s3m_param & 0x0f) == 0x0f) {
                        s3m_ch_vol[s3m_ch] += s3m_param >> 4;
                        if (s3m_ch_vol[s3m_ch] > 64)
                            s3m_ch_vol[s3m_ch] = 64;
                    }
                    if ((s3m_param & 0xf0) == 0xf0) {
                        s3m_ch_vol[s3m_ch] -= s3m_param & 0x0f;
                        if (s3m_ch_vol[s3m_ch] > 64)
                            s3m_ch_vol[s3m_ch] = 0;
                    }
                    break;
                case 5:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    if (s3m_param >= 0xe0) {
                        if ((int)s3m_ch_period[s3m_ch] <= 32255 - ((s3m_param & 0x0f) << 2)) {
                            if ((s3m_param & 0xf0) == 0xf0) {
                                s3m_ch_period[s3m_ch] += (s3m_param & 0x0f) << 2;
                                mixer_channel_pitch[s3m_ch] =
                                    scale_s3m_rate(s3m_ch_period[s3m_ch], s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
                            }
                            if ((s3m_param & 0xf0) == 0xe0) {
                                s3m_ch_period[s3m_ch] += s3m_param & 0x0f;
                                mixer_channel_pitch[s3m_ch] =
                                    scale_s3m_rate(s3m_ch_period[s3m_ch], s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
                            }
                        } else {
                            mixer_sample_ids[s3m_ch] = 0xffff;
                        }
                        s3m_effect = 0;
                    }
                    break;
                case 6:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    if (s3m_param >= 0xe0) {
                        if ((int)s3m_ch_period[s3m_ch] >= 512 + ((s3m_param & 0x0f) << 2)) {
                            if ((s3m_param & 0xf0) == 0xf0) {
                                s3m_ch_period[s3m_ch] -= (s3m_param & 0x0f) << 2;
                                mixer_channel_pitch[s3m_ch] =
                                    scale_s3m_rate(s3m_ch_period[s3m_ch], s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
                            }
                            if ((s3m_param & 0xf0) == 0xe0) {
                                s3m_ch_period[s3m_ch] -= s3m_param & 0x0f;
                                mixer_channel_pitch[s3m_ch] =
                                    scale_s3m_rate(s3m_ch_period[s3m_ch], s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
                            }
                        } else {
                            mixer_sample_ids[s3m_ch] = 0xffff;
                        }
                        s3m_effect = 0;
                    }
                    break;
                case 7:
                    break;
                case 8:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    s3m_ch_wave_param[s3m_ch] = s3m_param;
                    break;
                case 9:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    break;
                case 10:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    if (s3m_note == 0xff || !s3m_note)
                        s3m_note = s3m_ch_arp_note[s3m_ch];
                    s3m_ch_delay_cnt[s3m_ch] = 0;
                    s3m_ch_arp_note[s3m_ch] = s3m_note;
                    s3m_note = (unsigned char)((s3m_note & 0x0f) + (s3m_param >> 4));
                    if (s3m_note >= 12)
                        s3m_note += 4;
                    s3m_note += s3m_ch_arp_note[s3m_ch] & 0xf0;
                    s3m_ch_aux1[s3m_ch] = (unsigned short)((int)s3m_note << 8);
                    s3m_note = (unsigned char)((s3m_ch_arp_note[s3m_ch] & 0x0f) + (s3m_param & 0x0f));
                    if (s3m_note >= 12)
                        s3m_note += 4;
                    s3m_note += s3m_ch_arp_note[s3m_ch] & 0xf0;
                    s3m_ch_aux1[s3m_ch] += s3m_note;
                    break;
                case 11:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    break;
                case 12:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    break;
                case 15:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    mixer_channel_mode[s3m_ch] = (int)s3m_param << 8;
                    mixer_sample_ids[s3m_ch] = s3m_ch_inst[s3m_ch];
                    s3m_effect = 0;
                    s3m_param = 0;
                    break;
                case 17:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    break;
                case 18:
                    if (!s3m_param)
                        s3m_param = s3m_ch_param[s3m_ch];
                    s3m_ch_wave_param[s3m_ch] = s3m_param;
                    break;
                case 19:
                    switch (s3m_param >> 4) {
                    case 0:
                        s3m_effect = 0;
                        s3m_param = 0;
                        ++s3m_stat_s0;
                        break;
                    case 1:
                        s3m_effect = 0;
                        s3m_param = 0;
                        ++s3m_stat_s1;
                        break;
                    case 2:
                        s3m_finetune_override = s3m_finetune_rates[s3m_param & 0x0f];
                        s3m_effect = 0;
                        s3m_param = 0;
                        break;
                    case 3:
                        s3m_ch_waveform[s3m_ch] =
                            (unsigned char)((s3m_ch_waveform[s3m_ch] & 0xfc) | (s3m_param & 3));
                        s3m_effect = 0;
                        s3m_param = 0;
                        break;
                    case 4:
                        s3m_ch_waveform[s3m_ch] =
                            (unsigned char)((s3m_ch_waveform[s3m_ch] & 0xf3) | ((s3m_param & 3) << 2));
                        s3m_effect = 0;
                        s3m_param = 0;
                        break;
                    case 8:
                        mixer_channel_pan[s3m_ch] = (int)(s3m_param & 0x0f) << 12;
                        s3m_effect = 0;
                        s3m_param = 0;
                        break;
                    case 10:
                        s3m_effect = 0;
                        s3m_param = 0;
                        ++s3m_stat_sa;
                        break;
                    case 11:
                        if (!(s3m_param & 0x0f)) {
                            if (!s3m_loop_active)
                                s3m_loop_row = s3m_current_row;
                            else if (!s3m_loop_active) {
                                s3m_loop_count = s3m_param & 0x0f;
                                s3m_loop_active = 1;
                                s3m_pat_end = 1;
                                s3m_loop_jump = 1;
                                s3m_break_row = s3m_loop_row;
                            } else if (--s3m_loop_count) {
                                s3m_break_row = s3m_loop_row;
                                s3m_pat_end = 1;
                                s3m_loop_jump = 1;
                            } else {
                                s3m_loop_active = 0;
                            }
                        }
                        s3m_effect = 0;
                        s3m_param = 0;
                        break;
                    case 12:
                        s3m_ch_delay_cnt[s3m_ch] = s3m_param & 0x0f;
                        break;
                    case 13:
                        break;
                    case 14:
                        s3m_pat_delay = (unsigned char)((s3m_param & 0x0f) + 1);
                        break;
                    case 15:
                        s3m_effect = 0;
                        s3m_param = 0;
                        ++s3m_stat_sf;
                        break;
                    default:
                        s3m_effect = 0;
                        s3m_param = 0;
                        ++s3m_stat_unknown;
                        break;
                    }
                    break;
                case 20:
                    if (s3m_param) {
                        s3m_tempo = s3m_param;
                        mixer_tick_period = (unsigned short)(31250 / s3m_tempo);
                    }
                    s3m_effect = 0;
                    s3m_param = 0;
                    break;
                case 22:
                    s3m_global_volume = s3m_param;
                    s3m_effect = 0;
                    s3m_param = 0;
                    break;
                default:
                    s3m_effect = 0;
                    s3m_param = 0;
                    ++s3m_stat_unknown;
                    break;
                }
                s3m_ch_eff[s3m_ch] = s3m_effect;
                s3m_ch_param[s3m_ch] = s3m_param;
            }
            if (s3m_ch != 0xff) {
                if (!s3m_finetune_override) {
                    mixer_channel_pitch[s3m_ch] =
                        scale_s3m_rate(s3m_ch_period[s3m_ch], s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
                } else {
                    mixer_channel_pitch[s3m_ch] =
                        scale_s3m_rate(s3m_ch_period[s3m_ch], s3m_finetune_override_packed >> 16);
                    s3m_finetune_override = 0;
                }
                mixer_channel_volume[s3m_ch] = ((int)s3m_ch_vol[s3m_ch] * (int)s3m_global_volume) << 4;
            }
        }
        s3m_current_row++;
        if (s3m_current_row >= 64)
            s3m_pat_end = 1;
        s3m_tick_rem = (unsigned char)(s3m_speed * s3m_pat_delay);
    }

    if (!s3m_tick_rem)
        return;

    for (s3m_ch = 0; s3m_ch != 16; ++s3m_ch) {
        if (!s3m_ch_eff[s3m_ch])
            continue;
        s3m_effect = s3m_ch_eff[s3m_ch];
        s3m_param = s3m_ch_param[s3m_ch];
        switch (s3m_effect) {
        case 4:
            if (!(s3m_param & 0x0f) && s3m_tick_rem != s3m_speed) {
                s3m_ch_vol[s3m_ch] += s3m_param >> 4;
                if (s3m_ch_vol[s3m_ch] > 64)
                    s3m_ch_vol[s3m_ch] = 64;
            }
            if (!(s3m_param & 0xf0) && s3m_tick_rem != s3m_speed) {
                if ((int)s3m_ch_vol[s3m_ch] >= (int)(s3m_param & 0x0f))
                    s3m_ch_vol[s3m_ch] -= s3m_param & 0x0f;
                else
                    s3m_ch_vol[s3m_ch] = 0;
            }
            mixer_channel_volume[s3m_ch] = ((int)s3m_ch_vol[s3m_ch] * (int)s3m_global_volume) << 4;
            break;
        case 5:
            if (s3m_param < 0xe0) {
                if ((int)s3m_ch_period[s3m_ch] <= 32255 - ((int)s3m_param << 2)) {
                    s3m_ch_period[s3m_ch] += s3m_param << 2;
                    mixer_channel_pitch[s3m_ch] =
                        scale_s3m_rate(s3m_ch_period[s3m_ch], s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
                } else {
                    mixer_sample_ids[s3m_ch] = 0xffff;
                }
            }
            break;
        case 6:
            if (s3m_param < 0xe0) {
                if ((int)s3m_ch_period[s3m_ch] >= 512 + ((int)s3m_param << 2)) {
                    s3m_ch_period[s3m_ch] -= s3m_param << 2;
                    mixer_channel_pitch[s3m_ch] =
                        scale_s3m_rate(s3m_ch_period[s3m_ch], s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
                } else {
                    mixer_sample_ids[s3m_ch] = 0xffff;
                }
            }
            break;
        case 7:
            if (s3m_ch_porta_dst[s3m_ch] != s3m_ch_period[s3m_ch]) {
                s3m_porta_speed[s3m_ch] = s3m_param;
                if (s3m_ch_porta_dst[s3m_ch] > s3m_ch_period[s3m_ch]) {
                    s3m_ch_period[s3m_ch] += s3m_param << 2;
                    if (s3m_ch_period[s3m_ch] > s3m_ch_porta_dst[s3m_ch])
                        s3m_ch_period[s3m_ch] = s3m_ch_porta_dst[s3m_ch];
                } else {
                    if (((int)s3m_param << 2) <= (int)s3m_ch_period[s3m_ch])
                        s3m_ch_period[s3m_ch] -= s3m_param << 2;
                    else
                        s3m_ch_period[s3m_ch] = 0;
                    if (s3m_ch_period[s3m_ch] < s3m_ch_porta_dst[s3m_ch])
                        s3m_ch_period[s3m_ch] = s3m_ch_porta_dst[s3m_ch];
                }
                mixer_channel_pitch[s3m_ch] =
                    scale_s3m_rate(s3m_ch_period[s3m_ch], s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
            }
            break;
        case 8:
            switch (s3m_ch_waveform[s3m_ch] & 3) {
            case 0:
                s3m_wave_delta = ((((s3m_ch_wave_param[s3m_ch] & 0x0f) << 2) *
                                   s3m_vibrato_table[s3m_ch_wave_pos[s3m_ch]]) + 1) >> 9;
                break;
            case 1:
                s3m_wave_delta = ((32 - s3m_ch_wave_pos[s3m_ch]) *
                                  ((s3m_ch_wave_param[s3m_ch] & 0x0f) << 2)) >> 4;
                break;
            case 2:
                s3m_wave_delta = (s3m_vibrato_table[s3m_ch_wave_pos[s3m_ch]] >= 0) ?
                    ((s3m_ch_wave_param[s3m_ch] & 0x0f) << 2) :
                    -((s3m_ch_wave_param[s3m_ch] & 0x0f) << 2);
                break;
            case 3:
                s3m_wave_delta = ((((s3m_ch_wave_param[s3m_ch] & 0x0f) << 2) * (rand() - 16384)) >> 14);
                break;
            }
            if (s3m_tick_rem != s3m_speed) {
                s3m_ch_wave_pos[s3m_ch] += s3m_ch_wave_param[s3m_ch] >> 4;
                if (s3m_ch_wave_pos[s3m_ch] >= 64)
                    s3m_ch_wave_pos[s3m_ch] -= 64;
            }
            mixer_channel_pitch[s3m_ch] =
                scale_s3m_rate((unsigned short)(s3m_ch_period[s3m_ch] + s3m_wave_delta), s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
            break;
        case 9:
            if ((int)s3m_ch_tremor_on[s3m_ch] < (s3m_param >> 4) + 1) {
                ++s3m_ch_tremor_on[s3m_ch];
                mixer_channel_volume[s3m_ch] = ((int)s3m_ch_vol[s3m_ch] * (int)s3m_global_volume) << 4;
            } else if ((int)s3m_ch_tremor_off[s3m_ch] < (s3m_param >> 4) + 1) {
                ++s3m_ch_tremor_off[s3m_ch];
                mixer_channel_volume[s3m_ch] = 0;
                if ((int)s3m_ch_tremor_off[s3m_ch] >= (s3m_param >> 4) + 1) {
                    s3m_ch_tremor_on[s3m_ch] = 0;
                    s3m_ch_tremor_off[s3m_ch] = 0;
                }
            }
            break;
        case 10:
            switch (s3m_ch_delay_cnt[s3m_ch]) {
            case 0:
                s3m_note = s3m_ch_arp_note[s3m_ch];
                s3m_ch_delay_cnt[s3m_ch] = 1;
                break;
            case 1:
                s3m_note = (unsigned char)(s3m_ch_aux1[s3m_ch] >> 8);
                s3m_ch_delay_cnt[s3m_ch] = 2;
                break;
            case 2:
                s3m_note = (unsigned char)s3m_ch_aux1[s3m_ch];
                s3m_ch_delay_cnt[s3m_ch] = 0;
                break;
            }
            mixer_channel_pitch[s3m_ch] =
                scale_s3m_rate((unsigned short)((int)s3m_base_periods[s3m_note & 0x0f] >> (s3m_note >> 4)), s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
            break;
        case 11:
            switch (s3m_ch_waveform[s3m_ch] & 3) {
            case 0:
                s3m_wave_delta = ((((s3m_ch_wave_param[s3m_ch] & 0x0f) << 2) *
                                   s3m_vibrato_table[s3m_ch_wave_pos[s3m_ch]]) + 1) >> 9;
                break;
            case 1:
                s3m_wave_delta = ((32 - s3m_ch_wave_pos[s3m_ch]) *
                                  ((s3m_ch_wave_param[s3m_ch] & 0x0f) << 2)) >> 4;
                break;
            case 2:
                s3m_wave_delta = (s3m_vibrato_table[s3m_ch_wave_pos[s3m_ch]] >= 0) ?
                    ((s3m_ch_wave_param[s3m_ch] & 0x0f) << 2) :
                    -((s3m_ch_wave_param[s3m_ch] & 0x0f) << 2);
                break;
            case 3:
                s3m_wave_delta = ((((s3m_ch_wave_param[s3m_ch] & 0x0f) << 2) * (rand() - 16384)) >> 14);
                break;
            }
            if (s3m_tick_rem != s3m_speed) {
                s3m_ch_wave_pos[s3m_ch] += s3m_ch_wave_param[s3m_ch] >> 4;
                if (s3m_ch_wave_pos[s3m_ch] >= 64)
                    s3m_ch_wave_pos[s3m_ch] -= 64;
            }
            mixer_channel_pitch[s3m_ch] =
                scale_s3m_rate((unsigned short)(s3m_ch_period[s3m_ch] + s3m_wave_delta), s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
            if (s3m_param) {
                if (!(s3m_param & 0x0f) && s3m_tick_rem != s3m_speed) {
                    s3m_ch_vol[s3m_ch] += s3m_param >> 4;
                    if (s3m_ch_vol[s3m_ch] > 64)
                        s3m_ch_vol[s3m_ch] = 64;
                }
                if (!(s3m_param & 0xf0) && s3m_tick_rem != s3m_speed) {
                    s3m_ch_vol[s3m_ch] -= s3m_param & 0x0f;
                    if (s3m_ch_vol[s3m_ch] > 64)
                        s3m_ch_vol[s3m_ch] = 0;
                }
            }
            mixer_channel_volume[s3m_ch] = ((int)s3m_ch_vol[s3m_ch] * (int)s3m_global_volume) << 4;
            break;
        case 12:
            if (s3m_ch_porta_dst[s3m_ch] != s3m_ch_period[s3m_ch]) {
                if (s3m_ch_porta_dst[s3m_ch] > s3m_ch_period[s3m_ch]) {
                    s3m_ch_period[s3m_ch] += s3m_porta_speed[s3m_ch] << 2;
                    if (s3m_ch_period[s3m_ch] > s3m_ch_porta_dst[s3m_ch])
                        s3m_ch_period[s3m_ch] = s3m_ch_porta_dst[s3m_ch];
                } else {
                    if (((int)s3m_porta_speed[s3m_ch] << 2) <= (int)s3m_ch_period[s3m_ch])
                        s3m_ch_period[s3m_ch] -= s3m_porta_speed[s3m_ch] << 2;
                    else
                        s3m_ch_period[s3m_ch] = 0;
                    if (s3m_ch_period[s3m_ch] < s3m_ch_porta_dst[s3m_ch])
                        s3m_ch_period[s3m_ch] = s3m_ch_porta_dst[s3m_ch];
                }
                mixer_channel_pitch[s3m_ch] =
                    scale_s3m_rate(s3m_ch_period[s3m_ch], s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
            }
            if (s3m_param) {
                if (!(s3m_param & 0x0f) && s3m_tick_rem != s3m_speed) {
                    s3m_ch_vol[s3m_ch] += s3m_param >> 4;
                    if (s3m_ch_vol[s3m_ch] > 64)
                        s3m_ch_vol[s3m_ch] = 64;
                }
                if (!(s3m_param & 0xf0) && s3m_tick_rem != s3m_speed) {
                    s3m_ch_vol[s3m_ch] -= s3m_param & 0x0f;
                    if (s3m_ch_vol[s3m_ch] > 64)
                        s3m_ch_vol[s3m_ch] = 0;
                }
            }
            mixer_channel_volume[s3m_ch] = ((int)s3m_ch_vol[s3m_ch] * (int)s3m_global_volume) << 4;
            break;
        case 17: {
            int _ms = s3m_speed;
            if (((s3m_pat_delay * _ms - s3m_tick_rem) % (s3m_param & 0x0f)) == 0 &&
                (s3m_speed * s3m_pat_delay) != s3m_tick_rem) {
                mixer_sample_ids[s3m_ch] = s3m_ch_inst[s3m_ch];
                switch (s3m_param >> 4) {
                case 1:
                    if (s3m_ch_vol[s3m_ch] >= 1) s3m_ch_vol[s3m_ch] -= 1; else s3m_ch_vol[s3m_ch] = 0;
                    break;
                case 2:
                    if (s3m_ch_vol[s3m_ch] >= 2) s3m_ch_vol[s3m_ch] -= 2; else s3m_ch_vol[s3m_ch] = 0;
                    break;
                case 3:
                    if (s3m_ch_vol[s3m_ch] >= 4) s3m_ch_vol[s3m_ch] -= 4; else s3m_ch_vol[s3m_ch] = 0;
                    break;
                case 4:
                    if (s3m_ch_vol[s3m_ch] >= 8) s3m_ch_vol[s3m_ch] -= 8; else s3m_ch_vol[s3m_ch] = 0;
                    break;
                case 5:
                    if (s3m_ch_vol[s3m_ch] >= 16) s3m_ch_vol[s3m_ch] -= 16; else s3m_ch_vol[s3m_ch] = 0;
                    break;
                case 6:
                    s3m_ch_vol[s3m_ch] = (unsigned char)((s3m_ch_vol[s3m_ch] * 2) / 3);
                    break;
                case 7:
                    s3m_ch_vol[s3m_ch] >>= 1;
                    break;
                case 9:
                    s3m_ch_vol[s3m_ch] += 1; if (s3m_ch_vol[s3m_ch] > 64) s3m_ch_vol[s3m_ch] = 64;
                    break;
                case 10:
                    s3m_ch_vol[s3m_ch] += 2; if (s3m_ch_vol[s3m_ch] > 64) s3m_ch_vol[s3m_ch] = 64;
                    break;
                case 11:
                    s3m_ch_vol[s3m_ch] += 4; if (s3m_ch_vol[s3m_ch] > 64) s3m_ch_vol[s3m_ch] = 64;
                    break;
                case 12:
                    s3m_ch_vol[s3m_ch] += 8; if (s3m_ch_vol[s3m_ch] > 64) s3m_ch_vol[s3m_ch] = 64;
                    break;
                case 13:
                    s3m_ch_vol[s3m_ch] += 16; if (s3m_ch_vol[s3m_ch] > 64) s3m_ch_vol[s3m_ch] = 64;
                    break;
                case 14:
                    s3m_ch_vol[s3m_ch] = (unsigned char)((s3m_ch_vol[s3m_ch] * 3) / 2);
                    if (s3m_ch_vol[s3m_ch] > 64) s3m_ch_vol[s3m_ch] = 64;
                    break;
                case 15:
                    s3m_ch_vol[s3m_ch] <<= 1;
                    if (s3m_ch_vol[s3m_ch] > 64) s3m_ch_vol[s3m_ch] = 64;
                    break;
                }
                mixer_channel_volume[s3m_ch] = ((int)s3m_ch_vol[s3m_ch] * (int)s3m_global_volume) << 4;
            }
            break;
        }
        case 18:
            switch ((s3m_ch_waveform[s3m_ch] & 0x0c) >> 2) {
            case 0:
                s3m_wave_delta = ((s3m_ch_wave_param[s3m_ch] & 0x0f) *
                                  s3m_vibrato_table[s3m_ch_wave_pos[s3m_ch]]) >> 8;
                break;
            case 1:
                s3m_wave_delta = ((32 - s3m_ch_wave_pos[s3m_ch]) *
                                  (s3m_ch_wave_param[s3m_ch] & 0x0f)) >> 6;
                break;
            case 2:
                s3m_wave_delta = (s3m_vibrato_table[s3m_ch_wave_pos[s3m_ch]] >= 0) ?
                    (s3m_ch_wave_param[s3m_ch] & 0x0f) :
                    -(s3m_ch_wave_param[s3m_ch] & 0x0f);
                break;
            case 3:
                s3m_wave_delta = ((rand() - 16384) * (s3m_ch_wave_param[s3m_ch] & 0x0f)) >> 13;
                break;
            }
            if (s3m_tick_rem != s3m_speed) {
                s3m_ch_wave_pos[s3m_ch] += s3m_ch_wave_param[s3m_ch] >> 4;
                s3m_ch_wave_pos[s3m_ch] &= 0x3f;
            }
            s3m_wave_delta += s3m_ch_vol[s3m_ch];
            if (s3m_wave_delta < 0)
                s3m_wave_delta = 0;
            if (s3m_wave_delta > 64)
                s3m_wave_delta = 64;
            mixer_channel_volume[s3m_ch] = (s3m_wave_delta * (int)s3m_global_volume) << 4;
            break;
        case 19:
            switch (s3m_param >> 4) {
            case 12:
                if (s3m_ch_delay_cnt[s3m_ch]) {
                    --s3m_ch_delay_cnt[s3m_ch];
                } else {
                    mixer_sample_ids[s3m_ch] = 0xffff;
                    s3m_ch_eff[s3m_ch] = 0;
                    s3m_ch_param[s3m_ch] = 0;
                }
                break;
            case 13:
                if (s3m_ch_delay_cnt[s3m_ch]) {
                    --s3m_ch_delay_cnt[s3m_ch];
                } else {
                    s3m_pack = (unsigned char)(s3m_ch_aux1[s3m_ch] >> 8);
                    s3m_vol = (unsigned char)s3m_ch_aux1[s3m_ch];
                    s3m_note = (unsigned char)(s3m_ch_aux2[s3m_ch] >> 8);
                    s3m_inst = s3m_ch_aux2[s3m_ch] & 0xff;
                    if (s3m_pack & 0x20) {
                        if (!s3m_inst) {
                            s3m_inst = s3m_ch_inst[s3m_ch];
                            if (!s3m_inst) {
                                s3m_note = 0;
                            } else if (s3m_note == 0xff || !s3m_note) {
                                s3m_ch_vol[s3m_ch] = s3m_instrument_volumes[s3m_inst];
                            }
                        } else {
                            s3m_ch_inst[s3m_ch] = s3m_inst;
                            s3m_ch_vol[s3m_ch] = s3m_instrument_volumes[s3m_inst];
                        }
                        mixer_sample_ids[s3m_ch] = s3m_inst;
                        if (s3m_note != 0xff && s3m_note) {
                            s3m_ch_period[s3m_ch] =
                                (unsigned short)((int)s3m_base_periods[s3m_note & 0x0f] >> (s3m_note >> 4));
                        }
                    }
                    if (s3m_pack & 0x40)
                        s3m_ch_vol[s3m_ch] = s3m_vol;
                    mixer_channel_pitch[s3m_ch] =
                        scale_s3m_rate(s3m_ch_period[s3m_ch], s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
                    mixer_channel_volume[s3m_ch] = ((int)s3m_ch_vol[s3m_ch] * (int)s3m_global_volume) << 4;
                    s3m_ch_eff[s3m_ch] = 0;
                    s3m_ch_param[s3m_ch] = 0;
                }
                break;
            }
            break;
        case 21:
            switch (s3m_ch_waveform[s3m_ch] & 3) {
            case 0:
                s3m_wave_delta = (((s3m_ch_wave_param[s3m_ch] & 0x0f) *
                                   s3m_vibrato_table[s3m_ch_wave_pos[s3m_ch]]) + 1) >> 9;
                break;
            case 1:
                s3m_wave_delta = ((32 - s3m_ch_wave_pos[s3m_ch]) *
                                  (s3m_ch_wave_param[s3m_ch] & 0x0f)) >> 4;
                break;
            case 2:
                s3m_wave_delta = (s3m_vibrato_table[s3m_ch_wave_pos[s3m_ch]] >= 0) ?
                    (s3m_ch_wave_param[s3m_ch] & 0x0f) :
                    -((s3m_ch_wave_param[s3m_ch] & 0x0f) << 2);
                break;
            case 3:
                s3m_wave_delta = ((rand() - 16384) * (s3m_ch_wave_param[s3m_ch] & 0x0f)) >> 14;
                break;
            }
            if (s3m_tick_rem != s3m_speed) {
                s3m_ch_wave_pos[s3m_ch] += s3m_ch_wave_param[s3m_ch] >> 4;
                if (s3m_ch_wave_pos[s3m_ch] >= 64)
                    s3m_ch_wave_pos[s3m_ch] -= 64;
            }
            mixer_channel_pitch[s3m_ch] =
                scale_s3m_rate((unsigned short)(s3m_ch_period[s3m_ch] + s3m_wave_delta), s3m_instrument_rates[s3m_ch_inst[s3m_ch]]);
            break;
        }
    }
    s3m_pat_delay = 1;
    --s3m_tick_rem;
}

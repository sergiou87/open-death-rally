#include <string.h>
#include "fixed.h"
#include "music.h"
#define quantize_music_pan quantize_music_pan_orig
#include "soundcfg.h"
#undef quantize_music_pan
int quantize_music_pan(unsigned position);

#pragma pack(push, 1)
struct XmEnvPoint {
    unsigned short x;
    unsigned short y;
};
struct XmInstrumentData {
    unsigned header_size;
    char name[22];
    unsigned char type;
    unsigned short sample_count;
    unsigned sample_header_size;
    unsigned char sample_map[96];
    struct XmEnvPoint vol_points[12];
    struct XmEnvPoint pan_points[12];
    unsigned char vol_point_count;
    unsigned char pan_point_count;
    unsigned char vol_sustain_point;
    unsigned char vol_loop_start;
    unsigned char vol_loop_end;
    unsigned char pan_sustain_point;
    unsigned char pan_loop_start;
    unsigned char pan_loop_end;
    unsigned char vol_type;
    unsigned char pan_type;
    unsigned char vib_type;
    unsigned char vib_sweep;
    unsigned char vib_depth;
    unsigned char vib_rate;
    unsigned short vol_fadeout;
    unsigned short reserved[2];
};
struct XmEnvState {
    int vol_point;
    int vol_tick;
    int vol_skip;
    int fadeout;
    int pan_point;
    int pan_tick;
    int pan_skip;
    int vib_sweep_pos;
    unsigned char vib_pos;
    unsigned char key_off;
};
#pragma pack(pop)

extern volatile unsigned char xm_tick_flag_a;
extern unsigned char xm_tick_lock;
extern unsigned char xm_instrument_present[256];
extern struct XmInstrumentData **xm_instruments;
extern int xm_pattern_count;
extern struct XmSampleHeader **xm_samples;
extern int xm_channel_count;
extern unsigned short *xm_instrument_first_sample;
extern unsigned char **xm_patterns;
extern unsigned short *xm_pattern_rows;
extern unsigned char *xm_orders;
extern unsigned short xm_restart_position;
extern unsigned short xm_order_count;

extern int xm_temp_period[32];
extern signed char xm_temp_vol[32];
extern struct XmEnvState xm_env[32];
extern unsigned char xm_tremor_off[32];
extern unsigned char xm_tremor_on[32];
extern unsigned char xm_tremolo_ctrl[32];
extern unsigned char xm_tremolo_param[32];
extern unsigned char xm_tremolo_pos[32];
extern unsigned char xm_vib_ctrl[32];
extern unsigned char xm_vib_param[32];
extern unsigned char xm_vib_pos[32];
extern unsigned char xm_porta_speed[32];
extern int xm_porta_target[32];
extern unsigned short xm_delay_note_inst[32];
extern unsigned short xm_arp_notes[32];
extern unsigned char xm_arp_base_note[32];
extern unsigned char xm_fx_counter[32];
extern unsigned char xm_fx_param[32];
extern unsigned char xm_fx_cmd[32];
extern unsigned char xm_vol_col[32];
extern unsigned char xm_pan[32];
extern unsigned char xm_vol[32];
extern int xm_period[32];
extern unsigned short xm_sample[32];
extern unsigned short xm_inst[32];

extern signed char xm_finetune_override;
extern unsigned char xm_glissando;
extern unsigned char xm_loop_active;
extern unsigned char xm_loop_count;
extern unsigned char xm_loop_row;
extern unsigned char xm_pattern_delay;
extern unsigned char xm_tick_counter;
extern unsigned char xm_cur_pattern_rows;
extern unsigned char xm_break_row;
extern unsigned char xm_pattern_break;
extern unsigned char xm_pattern_loop_jump;
extern unsigned char *xm_pattern_ptr;

#define XM_ABS(v) ((v) > 0 ? (v) : -(v))

/* Zero-byte Watcom 10.6 register/scheduling constraint annotations */
extern void _ca(void);
#pragma aux _ca = "" parm nomemory [] modify nomemory exact [eax];
extern void _cb(void);
#pragma aux _cb = "" parm nomemory [] modify nomemory exact [ebx];
extern void _cbs(void);
#pragma aux _cbs = "" parm nomemory [] modify nomemory exact [ebx esi];
extern void _cc(void);
#pragma aux _cc = "" parm nomemory [] modify nomemory exact [ecx];
extern void _cd(void);
#pragma aux _cd = "" parm nomemory [] modify nomemory exact [edx];
extern void _cp(void);
#pragma aux _cp = "" parm nomemory [] modify nomemory exact [ebp];
extern void _cs(void);
#pragma aux _cs = "" parm nomemory [] modify nomemory exact [esi];
extern int _g0c(void);
#pragma aux _g0c = "" parm nomemory [] value [ecx] modify nomemory exact [];
extern void _g1c(int);
#pragma aux _g1c = "" parm nomemory [ecx] modify nomemory exact [];
extern void _k_adi(void);
#pragma aux _k_adi = "" parm nomemory [] modify nomemory exact [eax edx edi];
extern void _k_b(void);
#pragma aux _k_b = "" parm nomemory [] modify nomemory exact [ebx];
extern void _m_c(void);
#pragma aux _m_c = "" modify nomemory exact [ecx];
extern void _m_d(void);
#pragma aux _m_d = "" modify nomemory exact [edx];
extern void _nop(void);
#pragma aux _nop = "" parm nomemory [] modify nomemory exact [];
extern struct XmInstrumentData **_pa_in(struct XmInstrumentData **x);
#pragma aux _pa_in = "" parm nomemory [eax] value [eax] modify nomemory exact [];
extern unsigned char _pal(unsigned char);
#pragma aux _pal = "" parm nomemory [al] value [al] modify nomemory exact [];
extern unsigned short _pax(unsigned short);
#pragma aux _pax = "" parm nomemory [ax] value [ax] modify nomemory exact [];
extern unsigned char _pbl(unsigned char);
#pragma aux _pbl = "" parm nomemory [bl] value [bl] modify nomemory exact [];
extern unsigned char _pbl_u8(unsigned char x);
#pragma aux _pbl_u8 = "" parm nomemory [bl] value [bl] modify nomemory exact [];
extern void *_pd_ip(void *x);
#pragma aux _pd_ip = "" parm nomemory [edx] value [edx] modify nomemory exact [];
extern void _u_fs_d(unsigned short *);
#pragma aux _u_fs_d = "" parm nomemory [edx] modify nomemory exact [];
extern void _u_in_d(struct XmInstrumentData **);
#pragma aux _u_in_d = "" parm nomemory [edx] modify nomemory exact [];
extern void _u_ip_a(struct XmInstrumentData *);
#pragma aux _u_ip_a = "" parm nomemory [eax] modify nomemory exact [];
extern void _u_pp_d(unsigned char **);
#pragma aux _u_pp_d = "" parm nomemory [edx] modify nomemory exact [];
extern void _u_pr_b(unsigned short *);
#pragma aux _u_pr_b = "" parm nomemory [ebx] modify nomemory exact [];
extern void _u_sp_d(struct XmSampleHeader **);
#pragma aux _u_sp_d = "" parm nomemory [edx] modify nomemory exact [];
extern void _ua(int);
#pragma aux _ua = "" parm nomemory [eax] modify nomemory exact [];
extern void _ua_i(int);
#pragma aux _ua_i = "" parm nomemory [eax] modify nomemory exact [];
extern void _ua_nm(int);
#pragma aux _ua_nm = "" parm nomemory [eax] modify nomemory exact [];
extern void _ual(unsigned char);
#pragma aux _ual = "" parm nomemory [al] modify nomemory exact [];
extern void _uax_w(unsigned short);
#pragma aux _uax_w = "" parm nomemory [ax] modify nomemory exact [];
extern void _ub_i(int);
#pragma aux _ub_i = "" parm nomemory [ebx] modify nomemory exact [];
extern void _uc_i(int);
#pragma aux _uc_i = "" parm nomemory [ecx] modify nomemory exact [];
extern void _ud_i_nm(int x);
#pragma aux _ud_i_nm = "" parm nomemory [edx] modify nomemory exact [];
extern void _udl(unsigned char);
#pragma aux _udl = "" parm nomemory [dl] modify nomemory exact [];
extern void _usi_i_nm(int x);
#pragma aux _usi_i_nm = "" parm nomemory [esi] modify nomemory exact [];

void update_xm_music(void)
{
    unsigned short inst;
    unsigned char byte0;
    int step;
    unsigned char vol_tmp;
    volatile int ch;
    int note;
    int dp;
    unsigned char pan_tmp;
    unsigned char vol_col;
    int delta;
    unsigned char cmd;
    unsigned char param;
    int _d0, _d1, _d2, _d3;

    _d0 = 0; _d1 = 1; _d2 = 2; _d3 = 3;
    if (music_paused)
        return;

    if (xm_start_pending) {
        xm_current_order = 0;
        xm_pattern_loop_jump = 0;
        xm_pattern_break = _pbl(1);
        xm_current_row = 0;
        xm_break_row = 0;
        xm_cur_pattern_rows = 0;
        xm_tick_counter = 0;
        xm_pattern_delay = 1;
        xm_loop_row = 0;
        xm_loop_count = 0;
        xm_loop_active = 0;
        xm_glissando = 0;
        xm_finetune_override = 0;
        for (ch = 0; ch < 32; ++ch) {
            xm_inst[ch] = 0xffff;
            xm_sample[ch] = 0;
            xm_period[ch] = 0;
            xm_vol[ch] = 0;
            xm_pan[ch] = 0x80;
            xm_vol_col[ch] = 0;
            xm_fx_cmd[ch] = 0xff;
            xm_fx_param[ch] = 0;
            xm_fx_counter[ch] = 0;
            xm_arp_base_note[ch] = 0;
            xm_arp_notes[ch] = 0;
            xm_delay_note_inst[ch] = 0;
            xm_porta_target[ch] = 0;
            xm_porta_speed[ch] = 0;
            xm_tremor_on[ch] = 0;
            xm_tremor_off[ch] = 0;
            xm_vib_pos[ch] = 0;
            xm_vib_param[ch] = 0;
            xm_vib_ctrl[ch] = 0;
            xm_tremolo_pos[ch] = 0;
            xm_tremolo_param[ch] = 0;
            xm_tremolo_ctrl[ch] = 0;
            memset(&xm_env[ch], 0, sizeof(struct XmEnvState));
        }
        reset_mixer_channels();
        xm_start_pending = 0;
    }

    if ((int)xm_position_request != -1) {
        xm_current_order = (unsigned char)(((int)xm_position_request >> 8) & 0xff);
        xm_break_row = (unsigned char)xm_position_request;
        xm_pattern_break = 1;
        xm_pattern_loop_jump = 0;
        xm_position_request = (unsigned)-1;
    }

    if (!xm_tick_counter && !xm_tick_lock) {
        xm_tick_flag_a = 1;
        if (xm_pattern_break == 1) {
            order_retry:
            {
                if (!xm_pattern_loop_jump && xm_current_order >= xm_order_count) {
                    xm_current_order = (unsigned char)xm_restart_position;
                    for (ch = 0; ch < (sound_sample_context ? xm_channel_count : 32); ++ch) {
                        xm_inst[ch] = 0xffff;
                        xm_sample[ch] = 0;
                        xm_period[ch] = 0;
                        xm_vol[ch] = 0;
                        xm_pan[ch] = 0x80;
                        xm_vol_col[ch] = 0;
                        xm_fx_cmd[ch] = 0xff;
                        xm_fx_param[ch] = 0;
                        xm_fx_counter[ch] = 0;
                        xm_arp_base_note[ch] = 0;
                        xm_arp_notes[ch] = 0;
                        xm_delay_note_inst[ch] = 0;
                        xm_porta_target[ch] = 0;
                        xm_porta_speed[ch] = 0;
                        xm_tremor_on[ch] = 0;
                        xm_tremor_off[ch] = 0;
                        xm_vib_pos[ch] = 0;
                        xm_vib_param[ch] = 0;
                        xm_vib_ctrl[ch] = 0;
                        xm_tremolo_pos[ch] = 0;
                        xm_tremolo_param[ch] = 0;
                        xm_tremolo_ctrl[ch] = 0;
                        memset(&xm_env[ch], 0, sizeof(struct XmEnvState));
                        mixer_sample_ids[ch] = 0xffff;
                        mixer_channel_pitch[ch] = 0;
                        mixer_channel_volume[ch] = 0;
                        mixer_channel_pan[ch] = MIXER_PAN_CENTER;
                        mixer_channel_mode[ch] = 0;
                    }
                    xm_loop_row = 0;
                    xm_loop_count = 0;
                    xm_loop_active = 0;
                    xm_glissando = 0;
                    xm_finetune_override = 0;
                }
                if (!xm_pattern_loop_jump) {
                    if (xm_orders[xm_current_order] >= xm_pattern_count) {
                        ++xm_current_order;
                        goto order_retry;
                    }
                } else {
                    --xm_current_order;
                    xm_pattern_loop_jump = 0;
                }
            }
            xm_cur_pattern_rows = (unsigned char)xm_pattern_rows[xm_orders[xm_current_order]]; _u_pr_b(xm_pattern_rows);
            xm_pattern_ptr = *(xm_patterns + xm_orders[xm_current_order] + (_u_pp_d(xm_patterns), 0));
            ++xm_current_order;
            xm_current_row = 0;
            xm_pattern_break = 0;
            while (xm_break_row > 0) {
                byte0 = *xm_pattern_ptr++;
                if (byte0 & 0x80) {
                    if (byte0 & 1) xm_pattern_ptr++;
                    if (byte0 & 2) xm_pattern_ptr++;
                    if (byte0 & 4) xm_pattern_ptr++;
                    if (byte0 & 8) xm_pattern_ptr++;
                    if (byte0 & 0x10) xm_pattern_ptr++;
                } else {
                    xm_pattern_ptr += 4;
                }
                xm_break_row--;
                ++xm_current_row;
            }
        }

        for (ch = 0; ch < xm_channel_count; ++ch) {
            cmd = 0xff;
            note = 0;
            inst = 0;
            vol_col = 0;
            param = 0;
            xm_fx_cmd[ch] = 0xff;
            xm_vol_col[ch] &= 0x0f;

            byte0 = *xm_pattern_ptr++;
            if (byte0 & 0x80) {
                if (byte0 & 1) note = *xm_pattern_ptr++;
                if (byte0 & 2) inst = *xm_pattern_ptr++;
                if (byte0 & 4) vol_col = *xm_pattern_ptr++;
                if (byte0 & 8) cmd = *xm_pattern_ptr++;
                if (byte0 & 0x10) param = *xm_pattern_ptr++;
                if (cmd == 0xff && param != 0)
                    cmd = 0;
            } else {
                note = byte0;
                inst = *xm_pattern_ptr++;
                vol_col = *xm_pattern_ptr++;
                cmd = *xm_pattern_ptr++;
                param = *xm_pattern_ptr++;
            }

            if (inst && !xm_instrument_present[inst - 1])
                inst = 0;

            if (note == 0x61) {
                if (!inst && xm_inst[ch] != 0xffff)
                    xm_env[ch].key_off = 1;
                note = 0;
                inst = 0;
            }

            if (cmd == 0x0e && (param >> 4) == 9) {
                cmd = 0x1b;
                param &= 0x0f;
            }

            if ((vol_col >> 4) == 0x0f) {
                if ((vol_col & 0x0f) == 0)
                    vol_col |= (unsigned char)(xm_vol_col[ch] & 0x0f);
                if (xm_period[ch] == 0) {
                    cmd = 0xff;
                    note = 0;
                    param = 0;
                } else if (note != 0) {
                    if (inst != 0 && (int)inst - 1 != xm_inst[ch]) {
                        xm_inst[ch] = inst - 1;
                        xm_sample[ch] = xm_instrument_first_sample[xm_inst[ch]] + (_ca(), xm_instruments)[xm_inst[ch]]->sample_map[note - 1];
                        mixer_sample_ids[ch] = xm_sample[ch] + 1;
                    }
                    if (inst != 0) {
                        memset(&xm_env[ch], 0, sizeof(struct XmEnvState));
                        xm_vol[ch] = xm_samples[xm_sample[ch]]->volume;
                        xm_pan[ch] = _pal(xm_samples[xm_sample[ch]]->pan);
                    }
                    xm_porta_target[ch] = tracker_note_to_period(
                        (unsigned char)(note + xm_samples[xm_sample[ch]]->relative_note),
                        xm_samples[xm_sample[ch]]->fine);
                    note = 0;
                } else if (xm_porta_target[ch] == 0) {
                    vol_col = 0;
                }
                inst = 0;
                xm_vol_col[ch] = vol_col;
            }

            switch (cmd) {
            case 3:
                if (!param)
                    param = xm_fx_param[ch];
                if (xm_period[ch] == 0) {
                    cmd = 0xff;
                    note = 0;
                    param = 0;
                } else if (note != 0) {
                    if (inst != 0 && (int)inst - 1 != xm_inst[ch]) {
                        xm_inst[ch] = inst - 1;
                        xm_sample[ch] = ((xm_instruments[xm_inst[ch]]->sample_map[note - 1] + (_u_in_d(xm_instruments), 0)) + (int)(*(xm_instrument_first_sample + xm_inst[ch] + (_u_fs_d(xm_instrument_first_sample), 0)))) | (_cb(), 0);
                        mixer_sample_ids[ch] = xm_sample[ch] + 1;
                    }
                    if (inst != 0) {
                        memset(&xm_env[ch], 0, sizeof(struct XmEnvState));
                        xm_vol[ch] = xm_samples[xm_sample[ch]]->volume;
                        xm_pan[ch] = xm_samples[xm_sample[ch]]->pan;
                    }
                    xm_porta_target[ch] = tracker_note_to_period(
                        (unsigned char)(note + xm_samples[xm_sample[ch]]->relative_note),
                        xm_samples[xm_sample[ch]]->fine);
                    note = 0;
                } else {
                    if (xm_porta_target[ch] == 0) {
                        cmd = 0xff;
                        param = 0;
                    }
                }
                inst = 0;
                break;
            case 0x0e:
                if ((param >> 4) == 0x0d) {
                    xm_fx_counter[ch] = param & 0x0f;
                    if (!xm_fx_counter[ch])
                        xm_fx_counter[ch] = 0x0f;
                    xm_arp_notes[ch] = vol_col;
                    xm_delay_note_inst[ch] = (unsigned short)((note << 8) + inst);
                }
                break;
            case 0x14:
                if (xm_inst[ch] != 0xffff)
                    xm_env[ch].key_off = 1;
                note = 0;
                cmd = 0xff;
                inst = 0;
                param = 0;
                break;
            }

            if (note == 0 && inst != 0) {
                xm_inst[ch] = inst - 1;
                xm_sample[ch] = xm_instruments[xm_inst[ch]]->sample_map[note - 1] + xm_instrument_first_sample[xm_inst[ch]]; _u_fs_d(xm_instrument_first_sample);
                mixer_sample_ids[ch] = xm_sample[ch] + 1;
                xm_vol[ch] = xm_samples[(xm_sample[ch] | (_cd(), 0))]->volume;
                xm_pan[ch] = xm_samples[xm_sample[ch]]->pan;
                memset(&xm_env[ch], 0, sizeof(struct XmEnvState));
            }
            if (note != 0 && inst == 0) {
                mixer_sample_ids[ch] = xm_sample[ch] + 1;
                note += xm_samples[xm_sample[ch]]->relative_note;
                if (note < 1) note = 1;
                if (note > 0x76) note = 0x76;
                xm_period[ch] = tracker_note_to_period((unsigned char)note,
                                                       xm_samples[xm_sample[ch]]->fine);
                memset(&xm_env[ch], 0, sizeof(struct XmEnvState));
            }
            if (note != 0 && inst != 0) {
                xm_inst[ch] = inst - 1;
                xm_sample[ch] = xm_instrument_first_sample[xm_inst[ch]] + xm_instruments[xm_inst[ch]]->sample_map[note - 1];
                mixer_sample_ids[ch] = xm_sample[ch] + 1;
                note += xm_samples[xm_sample[ch]]->relative_note;
                if (note < 1) note = 1;
                if (note > 0x76) note = 0x76;
                xm_vol[ch] = _pbl_u8(xm_samples[xm_sample[ch]]->volume);
                xm_pan[ch] = xm_samples[xm_sample[ch]]->pan;
                xm_period[ch] = tracker_note_to_period((unsigned char)note,
                                                       xm_samples[xm_sample[ch]]->fine);
                memset(&xm_env[ch], 0, sizeof(struct XmEnvState));
            }

            if (vol_col >= 0x10 && vol_col <= 0x50) {
                xm_vol[ch] = vol_col - 0x10;
                vol_col = 0;
                xm_vol_col[ch] = 0;
            }

            switch (vol_col >> 4) {
            case 8:
                if (xm_vol[ch] >= (vol_col & 0x0f))
                    { _ca(); xm_vol[ch] -= vol_col & 0x0f; }
                else
                    xm_vol[ch] = 0;
                mixer_channel_volume[ch] = (xm_global_volume * xm_vol[ch]) << 4; _ua((xm_vol[ch] * xm_global_volume) << 4);
                xm_vol_col[ch] = 0;
                break;
            case 9:
                xm_vol[ch] += vol_col & 0x0f;
                if (xm_vol[ch] > 0x40)
                    xm_vol[ch] = 0x40;
                mixer_channel_volume[ch] = (xm_vol[ch] * xm_global_volume) << 4;
                xm_vol_col[ch] = 0;
                break;
            case 10:
                xm_vib_param[ch] = (unsigned char)((xm_vib_param[ch] & 0x0f) | ((vol_col & 0x0f) << 4));
                xm_vol_col[ch] = 0;
                break;
            case 11:
                if (vol_col & 0x0f) {
                    xm_vib_param[ch] |= (unsigned char)((xm_vib_param[ch] & 0xf0) | (vol_col & 0x0f));
                    if (xm_vib_ctrl[ch] & 4)
                        xm_vib_pos[ch] = 0;
                }
                xm_vol_col[ch] = vol_col;
                break;
            case 6:
            case 7:
            case 13:
            case 14:
                xm_vol_col[ch] = vol_col;
                break;
            case 12:
                xm_pan[ch] = _pal((unsigned char)((vol_col & 0x0f) * 0x11));
                xm_vol_col[ch] = 0;
                break;
            }

            switch (cmd) {
            case 0:
                if (!param)
                    param = xm_fx_param[ch];
                if (!note)
                    note = xm_arp_base_note[ch];
                xm_fx_counter[ch] = 0;
                xm_arp_base_note[ch] = (unsigned char)note;
                xm_arp_notes[ch] = (unsigned short)((xm_samples[xm_sample[ch]]->relative_note
                                   + xm_arp_base_note[ch] + (param >> 4)) << 8);
                xm_arp_notes[ch] += (unsigned short)(xm_samples[xm_sample[ch]]->relative_note
                                   + xm_arp_base_note[ch] + (param & 0x0f));
                break;
            case 1:
                if (!param) param = xm_fx_param[ch];
                break;
            case 2:
                if (!param) param = xm_fx_param[ch];
                break;
            case 4:
                if (!param) {
                    param = xm_fx_param[ch];
                } else if (xm_vib_ctrl[ch] & 4) {
                    xm_vib_pos[ch] = 0;
                }
                xm_vib_param[ch] = param;
                break;
            case 5:
                if (!param) param = xm_fx_param[ch];
                break;
            case 6:
                if (!param) param = xm_fx_param[ch];
                break;
            case 7:
                if (!param) {
                    param = xm_fx_param[ch];
                } else if (xm_tremolo_ctrl[ch] & 4) {
                    xm_tremolo_pos[ch] = 0;
                }
                xm_tremolo_param[ch] = param;
                break;
            case 8:
                xm_pan[ch] = param;
                cmd = 0xff;
                param = 0;
                break;
            case 9:
                if (!param) param = xm_fx_param[ch];
                mixer_channel_mode[ch] = param << 8;
                mixer_sample_ids[ch] = xm_sample[ch] + 1;
                cmd = 0xff;
                param = 0;
                break;
            case 10:
                if (!param) param = xm_fx_param[ch];
                break;
            case 11:
                xm_current_order = param;
                xm_pattern_break = 1;
                cmd = 0xff;
                param = 0;
                break;
            case 12:
                xm_vol[ch] = param;
                cmd = 0xff;
                param = 0;
                break;
            case 13:
                xm_pattern_break = 1;
                if ((param & 0x0f) > 9)
                    param += 6;
                param = (unsigned char)((param >> 4) * 10 + (param & 0x0f));
                xm_break_row = param;
                cmd = 0xff;
                param = 0;
                break;
            case 14:
                switch (param >> 4) {
                case 1:
                    if (!param)
                        param = (unsigned char)((xm_fx_param[ch] & 0x0f) | 0xe0);
                    if (xm_period[ch] >= ((param & 0x0f) << 2) + 1)
                        xm_period[ch] -= (param & 0x0f) << 2;
                    else
                        xm_period[ch] = 1;
                    cmd = 0xff;
                    param = 0;
                    break;
                case 2:
                    if (!param)
                        param = (unsigned char)((xm_fx_param[ch] & 0x0f) | 0xe0);
                    if (xm_period[ch] <= 0xf0400 - ((param & 0x0f) << 2))
                        xm_period[ch] += (param & 0x0f) << 2;
                    else
                        xm_period[ch] = 0xf0400;
                    cmd = 0xff;
                    param = 0;
                    break;
                case 3:
                    xm_glissando = (param & 0x0f) ? 1 : 0;
                    cmd = 0xff;
                    param = 0;
                    break;
                case 4:
                    xm_vib_ctrl[ch] = param & 7;
                    cmd = 0xff;
                    param = 0;
                    break;
                case 5:
                    xm_finetune_override = (signed char)((param & 0x0f) << 4);
                    cmd = 0xff;
                    param = 0;
                    break;
                case 6:
                    if ((param & 0x0f) == 0) {
                        if (!xm_loop_active)
                            xm_loop_row = xm_current_row;
                    } else if (!xm_loop_active) {
                        xm_loop_count = param & 0x0f;
                        xm_loop_active = 1;
                        xm_break_row = xm_loop_row;
                        xm_pattern_break = 1;
                        xm_pattern_loop_jump = 1;
                    } else {
                        xm_loop_count--;
                        if (xm_loop_count) {
                            xm_break_row = xm_loop_row;
                            xm_pattern_break = 1;
                            xm_pattern_loop_jump = 1;
                        } else {
                            xm_loop_active = 0;
                        }
                    }
                    cmd = 0xff;
                    param = 0;
                    break;
                case 7:
                    xm_tremolo_ctrl[ch] = param & 7;
                    cmd = 0xff;
                    param = 0;
                    break;
                case 10:
                    xm_vol[ch] += param & 0x0f;
                    if (xm_vol[ch] > 0x40)
                        xm_vol[ch] = 0x40;
                    mixer_channel_volume[ch] = (xm_vol[ch] * xm_global_volume) << 4;
                    break;
                case 11:
                    if (xm_vol[ch] >= (param & 0x0f))
                        xm_vol[ch] -= param & 0x0f;
                    else
                        xm_vol[ch] = 0;
                    mixer_channel_volume[ch] = (xm_vol[ch] * xm_global_volume) << 4;
                    break;
                case 12:
                    xm_fx_counter[ch] = param & 0x0f;
                    break;
                case 14:
                    xm_pattern_delay = (unsigned char)((param & 0x0f) + 1);
                    break;
                }
                break;
            case 15:
                if (param >= 0x20) {
                    xm_tempo = param;
                    mixer_tick_period = (unsigned short)(0x7a12 / param);
                } else if (param != 0) {
                    xm_speed = param;
                }
                cmd = 0xff;
                param = 0;
                break;
            case 16: {
                int j;
                xm_global_volume = param <= 0x40 ? param : 0x40;
                for (j = 0; j < xm_channel_count; ++j)
                    mixer_channel_volume[j] = (xm_global_volume * xm_vol[j]) << 4;
                cmd = 0xff;
                param = 0;
                break;
            }
            case 17:
                if (!param) param = xm_fx_param[ch];
                break;
            case 21:
                memset(&xm_env[ch], 0, sizeof(struct XmEnvState));
                xm_env[ch].vol_skip = param;
                xm_env[ch].pan_skip = param;
                cmd = 0xff;
                param = 0;
                break;
            case 25:
                if (!param) param = xm_fx_param[ch];
                break;
            case 27:
                if (!param) param = xm_fx_param[ch];
                break;
            case 29:
                if (!param) {
                    param = xm_fx_param[ch];
                    xm_tremor_on[ch] = 0;
                    xm_tremor_off[ch] = 0;
                }
                break;
            case 33:
                switch (param >> 4) {
                case 1:
                    if (!param)
                        param = (unsigned char)((xm_fx_param[ch] & 0x0f) | 0x10);
                    if (((int *)(((int)(&xm_period[ch])) | (_cb(), 0)))[0] >= (param & 0x0f) + 1)
                        xm_period[ch] -= param & 0x0f;
                    else
                        xm_period[ch] = 1;
                    break;
                case 2:
                    if (!param)
                        param = (unsigned char)((xm_fx_param[ch] & 0x0f) | 0x20);
                    if (xm_period[ch] <= 0xf0400 - (param & 0x0f))
                        xm_period[ch] += param & 0x0f;
                    else
                        xm_period[ch] = 0xf0400;
                    break;
                }
                cmd = 0xff;
                param = 0;
                break;
            }

            xm_fx_cmd[ch] = cmd;
            xm_fx_param[ch] = param;

            if (!xm_finetune_override) {
                mixer_channel_pitch[ch] = tracker_period_to_rate(xm_period[ch]);
            } else {
                mixer_channel_pitch[ch] = tracker_period_to_rate(
                    tracker_note_to_period((unsigned char)note, xm_finetune_override));
                xm_finetune_override = 0;
            }
            mixer_channel_volume[(_ca(), ch)] = (xm_vol[ch] * xm_global_volume) << 4;
            mixer_channel_pan[ch] = xm_pan[ch] << 8;
        }

        xm_current_row++;
        if (xm_current_row >= xm_cur_pattern_rows)
            xm_pattern_break = 1;
        xm_tick_counter = (unsigned char)(xm_speed * xm_pattern_delay);
    }

    for (ch = 0; ch < xm_channel_count; ++ch) {
        xm_temp_vol[ch] = -1;
        xm_temp_period[ch] = -1;
    }

    if (xm_tick_counter != xm_speed * xm_pattern_delay) {
        for (ch = 0; ch < xm_channel_count; ++ch) {
            switch (xm_vol_col[ch] >> 4) {
            case 6:
                if (xm_vol[ch] >= (xm_vol_col[ch] & 0x0f)) {
                    xm_vol[ch] -= xm_vol_col[ch] & 0x0f; _ual(xm_vol_col[ch] & 0x0f); }
                else
                    xm_vol[ch] = 0;
                mixer_channel_volume[ch] = (xm_vol[ch] * xm_global_volume) << 4;
                break;
            case 7:
                xm_vol[ch] += xm_vol_col[ch] & 0x0f;
                if (xm_vol[ch] > 0x40)
                    xm_vol[ch] = 0x40;
                mixer_channel_volume[ch] = (xm_vol[ch] * xm_global_volume) << 4;
                break;
            case 11:
                switch (xm_vib_ctrl[ch] & 3) {
                case 0:
                case 3:
                    delta = (tracker_vibrato_table[xm_vib_pos[ch]] * (xm_vib_param[ch] & 0x0f)) >> 6;
                    break;
                case 1:
                    delta = ((32 - xm_vib_pos[ch]) * (xm_vib_param[ch] & 0x0f)) >> 3;
                    break;
                case 2:
                    delta = ((tracker_vibrato_table[xm_vib_pos[ch]] >= 0)
                             ? (xm_vib_param[ch] & 0x0f) : -(xm_vib_param[ch] & 0x0f)) << 2;
                    break;
                }
                if (xm_tick_counter != xm_speed) {
                    xm_vib_pos[ch] += xm_vib_param[ch] >> 4;
                    if (xm_vib_pos[ch] >= 0x40)
                        xm_vib_pos[ch] -= 0x40;
                }
                mixer_channel_pitch[ch] = tracker_period_to_rate(xm_period[ch] + delta);
                xm_temp_period[ch] = xm_period[ch] + delta;
                break;
            case 13:
                if (xm_pan[ch] >= (xm_vol_col[ch] & 0x0f)) {
                    xm_pan[ch] -= xm_vol_col[ch] & 0x0f; _udl(xm_vol_col[ch] & 0x0f); }
                else
                    xm_pan[ch] = 0;
                mixer_channel_pan[ch] = xm_pan[ch] << 8;
                break;
            case 14:
                if (xm_pan[ch] <= 0xff - (xm_vol_col[ch] & 0x0f))
                    xm_pan[ch] += xm_vol_col[ch] & 0x0f;
                else
                    xm_pan[ch] = 0xff;
                mixer_channel_pan[ch] = xm_pan[ch] << 8;
                break;
            case 15:
                if (xm_porta_target[ch] != xm_period[ch]) {
                    xm_porta_speed[ch] = (unsigned char)((xm_vol_col[ch] & 0x0f) << 4);
                    if (xm_porta_target[ch] > xm_period[ch]) {
                        xm_period[ch] += (xm_vol_col[ch] & 0x0f) << 6;
                        if (xm_period[ch] > xm_porta_target[ch])
                            xm_period[ch] = xm_porta_target[ch];
                    } else {
                        if (xm_porta_target[ch] + ((xm_vol_col[ch] & 0x0f) << 6) <= xm_period[ch])
                            xm_period[ch] -= (xm_vol_col[ch] & 0x0f) << 6;
                        else
                            xm_period[ch] = xm_porta_target[ch];
                    }
                    if (!xm_glissando)
                        mixer_channel_pitch[ch] = tracker_period_to_rate(xm_period[ch]);
                    else
                        mixer_channel_pitch[ch] = tracker_period_to_rate(quantize_music_pan(xm_period[ch]));
                }
                break;
            }

            cmd = xm_fx_cmd[ch];
            param = xm_fx_param[ch];
            switch (cmd) {
            case 0:
                switch (xm_fx_counter[ch]) {
                case 0:
                    note = xm_arp_base_note[ch];
                    xm_fx_counter[ch] = 1;
                    break;
                case 1:
                    note = xm_arp_notes[ch] >> 8;
                    xm_fx_counter[ch] = 2;
                    break;
                case 2:
                    note = xm_arp_notes[ch] & 0xff;
                    xm_fx_counter[ch] = 0;
                    break;
                }
                mixer_channel_pitch[ch] = tracker_period_to_rate(
                    tracker_note_to_period((unsigned char)note, (*(xm_samples + xm_sample[ch] + (_u_sp_d(xm_samples), 0)))->fine));
                xm_temp_period[ch] = tracker_note_to_period((unsigned char)note, xm_samples[xm_sample[ch]]->fine);
                break;
            case 1:
                if (xm_period[ch] >= (param << 2) + 1)
                    xm_period[ch] -= param << 2;
                else
                    xm_period[ch] = 1;
                mixer_channel_pitch[ch] = tracker_period_to_rate(xm_period[ch]);
                break;
            case 2:
                if (xm_period[ch] <= 0xf0400 - (param << 2))
                    xm_period[ch] += param << 2;
                else
                    xm_period[ch] = 0xf0400;
                mixer_channel_pitch[ch] = tracker_period_to_rate(xm_period[ch]);
                break;
            case 3:
                if (xm_porta_target[ch] != xm_period[ch]) {
                    step = param << 2;
                    xm_porta_speed[ch] = param;
                    if (xm_porta_target[ch] > xm_period[ch]) {
                        if (xm_porta_target[ch] > xm_period[ch] + step)
                            xm_period[ch] += step;
                        else
                            xm_period[ch] = xm_porta_target[ch];
                    } else {
                        if (xm_period[ch] - step > xm_porta_target[ch])
                            xm_period[ch] -= step;
                        else
                            xm_period[ch] = xm_porta_target[ch];
                    }
                    if (!xm_glissando)
                        mixer_channel_pitch[ch] = tracker_period_to_rate(xm_period[ch]);
                    else
                        mixer_channel_pitch[ch] = tracker_period_to_rate(quantize_music_pan(xm_period[ch]));
                }
                break;
            case 4:
                switch (xm_vib_ctrl[ch] & 3) {
                case 0:
                case 3:
                    delta = (tracker_vibrato_table[xm_vib_pos[ch]] * (xm_vib_param[ch] & 0x0f)) >> (_ua(xm_vib_param[ch] & 0x0f), 6);
                    break;
                case 1:
                    delta = ((32 - xm_vib_pos[ch]) * (xm_vib_param[ch] & 0x0f)) >> 3;
                    break;
                case 2:
                    delta = ((tracker_vibrato_table[xm_vib_pos[ch]] >= 0)
                             ? (xm_vib_param[ch] & 0x0f) : -(xm_vib_param[ch] & 0x0f)) << 2;
                    break;
                }
                xm_vib_pos[ch] += xm_vib_param[ch] >> (_ca(), 4);
                if (xm_vib_pos[ch] >= 0x40)
                    xm_vib_pos[ch] -= 0x40;
                mixer_channel_pitch[ch] = tracker_period_to_rate(xm_period[ch] + delta);
                xm_temp_period[(_ca(), ch)] = xm_period[ch] + delta;
                break;
            case 5:
                if (xm_porta_target[ch] != xm_period[ch]) {
                    if (xm_porta_target[ch] > xm_period[ch]) {
                        xm_period[ch] += xm_porta_speed[ch] << 2;
                        if (xm_period[ch] > xm_porta_target[ch])
                            xm_period[ch] = xm_porta_target[ch];
                    } else {
                        if (xm_porta_target[ch] + (xm_porta_speed[ch] << 2) <= xm_period[ch])
                            xm_period[ch] -= xm_porta_speed[ch] << 2;
                        else
                            xm_period[ch] = xm_porta_target[ch];
                    }
                    if (!xm_glissando)
                        mixer_channel_pitch[ch] = tracker_period_to_rate(xm_period[ch]);
                    else
                        mixer_channel_pitch[ch] = tracker_period_to_rate(quantize_music_pan(xm_period[ch]));
                }
                xm_vol[ch] += param >> 4;
                if (xm_vol[ch] > 0x40) xm_vol[ch] = 0x40;
                if (xm_vol[ch] >= (param & 0x0f))
                    { _ca(); xm_vol[ch] -= param & 0x0f; }
                else
                    xm_vol[ch] = 0;
                mixer_channel_volume[ch] = ((xm_vol[ch] * xm_global_volume) << 4) | (_ca(), 0);
                break;
            case 6:
                switch (xm_vib_ctrl[ch] & 3) {
                case 0:
                case 3:
                    delta = (tracker_vibrato_table[xm_vib_pos[ch]] * (xm_vib_param[ch] & 0x0f)) >> 6;
                    break;
                case 1:
                    delta = ((32 - xm_vib_pos[ch]) * (xm_vib_param[ch] & 0x0f)) >> 3;
                    break;
                case 2:
                    delta = ((tracker_vibrato_table[xm_vib_pos[ch]] >= 0)
                             ? (xm_vib_param[ch] & 0x0f) : -(xm_vib_param[ch] & 0x0f)) << 2;
                    break;
                }
                xm_vib_pos[ch] += xm_vib_param[ch] >> 4;
                if (xm_vib_pos[ch] >= 0x40)
                    xm_vib_pos[ch] -= 0x40;
                mixer_channel_pitch[ch] = tracker_period_to_rate(xm_period[ch] + delta);
                xm_temp_period[(_ca(), ch)] = xm_period[ch] + delta;
                xm_vol[ch] += (_nop(), param) >> (_ca(), 4);
                if (xm_vol[ch] > 0x40) xm_vol[ch] = 0x40;
                if (xm_vol[ch] >= (param & 0x0f))
                    xm_vol[ch] -= param & 0x0f;
                else
                    xm_vol[ch] = 0;
                { int _v = xm_vol[ch]; mixer_channel_volume[ch] = ((_v * xm_global_volume) + (_ud_i_nm(_v), 0)) << 4; _ua_nm((_v * xm_global_volume) << 4); }
                break;
            case 7:
                switch (xm_tremolo_ctrl[ch] & 3) {
                case 0:
                case 3:
                    delta = (tracker_vibrato_table[xm_tremolo_pos[ch]] * (xm_tremolo_param[ch] & 0x0f)) >> 8;
                    break;
                case 1:
                    delta = ((32 - xm_tremolo_pos[ch]) * (xm_tremolo_param[ch] & 0x0f)) >> 6;
                    break;
                case 2:
                    delta = (tracker_vibrato_table[xm_tremolo_pos[ch]] >= 0)
                            ? (xm_tremolo_param[ch] & 0x0f) : -(xm_tremolo_param[ch] & 0x0f);
                    break;
                }
                if (xm_tick_counter != xm_speed) {
                    xm_tremolo_pos[ch] += xm_tremolo_param[ch] >> 4;
                    xm_tremolo_pos[ch] &= 0x3f;
                }
                delta += xm_vol[ch];
                if (delta < 0) delta = 0;
                if (delta > 0x40) delta = 0x40;
                mixer_channel_volume[ch] = (delta * xm_global_volume) << 4;
                xm_temp_vol[ch] = (signed char)((delta * xm_global_volume) << 4);
                break;
            case 10:
                xm_vol[ch] += ((_nop(), param) | (_cd(), 0)) >> 4;
                if (xm_vol[ch] > 0x40) xm_vol[ch] = 0x40;
                if (xm_vol[ch] >= (param & 0x0f))
                    xm_vol[ch] -= param & 0x0f;
                else
                    xm_vol[ch] = 0;
                mixer_channel_volume[ch] = (xm_vol[ch] * xm_global_volume) << 4;
                break;
            case 14:
                switch (param >> 4) {
                case 0x0c:
                    if (xm_fx_counter[ch]) {
                        xm_fx_counter[ch]--;
                    } else {
                        mixer_sample_ids[ch] = 0xffff;
                        xm_fx_cmd[ch] = 0xff;
                        xm_fx_param[ch] = 0;
                    }
                    break;
                case 0x0d:
                    if (xm_fx_counter[ch]) {
                        xm_fx_counter[ch]--;
                    } else {
                        vol_col = (unsigned char)xm_arp_notes[ch];
                        note = xm_delay_note_inst[ch] >> 8;
                        inst = xm_delay_note_inst[ch] & 0xff;
                        if (note == 0 && inst != 0) {
                            xm_inst[ch] = inst - 1;
                            { unsigned short _b = ((struct XmInstrumentData **)_pa_in(xm_instruments))[xm_inst[ch] | (_cd(), 0)]->sample_map[-1]; _k_adi(); _b += xm_instrument_first_sample[xm_inst[ch]]; xm_sample[ch] = _b; }
                            mixer_sample_ids[ch] = xm_sample[ch] + 1;
                            xm_vol[ch] = xm_samples[xm_sample[ch]]->volume;
                            xm_pan[ch] = xm_samples[xm_sample[ch]]->pan;
                            memset(&xm_env[ch], 0, sizeof(struct XmEnvState));
                        }
                        if (note != 0 && inst == 0) { _cp();
                            mixer_sample_ids[ch] = xm_sample[ch] + 1;
                            note += xm_samples[xm_sample[ch]]->relative_note;
                            if (note < 1) note = 1;
                            if (note > 0x76) note = 0x76;
                            xm_period[ch] = tracker_note_to_period((unsigned char)note,
                                                                   xm_samples[xm_sample[ch]]->fine);
                            memset(&xm_env[ch], 0, sizeof(struct XmEnvState));
                        }
                        if (note != 0 && inst != 0) {
                            xm_inst[ch] = inst - 1;
                            xm_sample[ch] = _pax((_usi_i_nm(note), xm_instrument_first_sample[xm_inst[ch]])) + (_ca(), xm_instruments)[xm_inst[ch] | (_cd(), 0)]->sample_map[note - 1];
                            { unsigned short _s = xm_sample[ch] + 1; mixer_sample_ids[ch] = _s; _uax_w(_s); }
                            { int _o = (xm_sample[ch] + (_cd(), 0)) * 4; note += (*(struct XmSampleHeader **)((char *)xm_samples + _o))->relative_note; _ud_i_nm(_o); }
                            if (note < 1) note = 1;
                            if (note > 0x76) note = 0x76;
                            xm_vol[ch] = xm_samples[xm_sample[ch] + (_ca(), 0)]->volume;
                            xm_pan[ch] = xm_samples[xm_sample[ch]]->pan;
                            xm_period[ch] = tracker_note_to_period((unsigned char)note,
                                                                   xm_samples[xm_sample[ch]]->fine);
                            memset(&xm_env[ch], 0, sizeof(struct XmEnvState));
                        }
                        xm_fx_cmd[ch] = 0xff;
                        xm_fx_param[ch] = 0;
                    }
                    break;
                }
                break;
            case 17: {
                int j;
                xm_global_volume += param >> 4;
                if (xm_global_volume > 0x40) xm_global_volume = 0x40;
                if (xm_global_volume >= (param & 0x0f))
                    xm_global_volume -= param & 0x0f;
                else
                    xm_global_volume = 0;
                for (j = 0; j < xm_channel_count; ++j)
                    mixer_channel_volume[j] = (xm_global_volume * xm_vol[j]) << 4;
                break;
            }
            case 25:
                if (xm_pan[ch] <= 0xff - ((param & 0xf0) >> 4))
                    xm_pan[ch] += (param & 0xf0) >> 4;
                else
                    xm_pan[ch] = 0xff;
                if ((_nop(), xm_pan[ch]) >= (_cd(), param & 0x0f))
                    xm_pan[ch] -= param & 0x0f;
                else
                    xm_pan[ch] = 0;
                mixer_channel_pan[ch] = xm_pan[ch] << 8;
                break;
            case 27: {
                if ((xm_speed * xm_pattern_delay - xm_tick_counter) % (param & 0x0f) == 0 && xm_speed * xm_pattern_delay != xm_tick_counter) {
                    mixer_sample_ids[ch] = xm_sample[ch] + 1;
                    switch (param >> 4) {
                    case 1:
                        if (xm_vol[ch] >= 1) xm_vol[ch]--; else xm_vol[ch] = 0;
                        break;
                    case 2:
                        if (xm_vol[ch] >= 2) xm_vol[ch] -= 2; else xm_vol[ch] = 0;
                        break;
                    case 3:
                        if (xm_vol[ch] >= 4) xm_vol[ch] -= 4; else xm_vol[ch] = 0;
                        break;
                    case 4:
                        if (xm_vol[ch] >= 8) xm_vol[ch] -= 8; else xm_vol[ch] = 0;
                        break;
                    case 5:
                        if (xm_vol[ch] >= 16) xm_vol[ch] -= 16; else xm_vol[ch] = 0;
                        break;
                    case 6:
                        xm_vol[ch] = (unsigned char)((xm_vol[ch] * 2) / 3);
                        break;
                    case 7:
                        xm_vol[ch] >>= 1;
                        break;
                    case 9:
                        xm_vol[ch]++;
                        if (xm_vol[ch] > 0x40) xm_vol[ch] = 0x40;
                        break;
                    case 10:
                        xm_vol[ch] += 2;
                        if (xm_vol[ch] > 0x40) xm_vol[ch] = 0x40;
                        break;
                    case 11:
                        xm_vol[ch] += 4;
                        if (xm_vol[ch] > 0x40) xm_vol[ch] = 0x40;
                        break;
                    case 12:
                        xm_vol[ch] += 8;
                        if (xm_vol[ch] > 0x40) xm_vol[ch] = 0x40;
                        break;
                    case 13:
                        xm_vol[ch] += 16;
                        if (xm_vol[ch] > 0x40) xm_vol[ch] = 0x40;
                        break;
                    case 14:
                        xm_vol[ch] = (unsigned char)((xm_vol[ch] * 3) / 2);
                        if (xm_vol[ch] > 0x40) xm_vol[ch] = 0x40;
                        break;
                    case 15:
                        xm_vol[ch] <<= 1;
                        if (xm_vol[ch] > 0x40) xm_vol[ch] = 0x40;
                        break;
                    }
                    mixer_channel_volume[ch] = (xm_vol[ch] * xm_global_volume) << 4;
                }
                break;
            }
            case 29: {
                if (xm_tremor_on[ch] < (param >> 4) + 1) { _ub_i(param >> 4);
                    xm_tremor_on[ch]++;
                    mixer_channel_volume[ch] = (xm_vol[ch] * xm_global_volume) << 4;
                } else if (xm_tremor_off[ch] < (param >> 4) + 1) {
                    xm_tremor_off[ch]++;
                    mixer_channel_volume[ch] = 0;
                    xm_temp_vol[ch] = 0;
                    if (xm_tremor_off[ch] >= (param >> 4) + 1) {
                        xm_tremor_on[ch] = 0;
                        xm_tremor_off[ch] = 0;
                    }
                }
                break;
            }
            }
        }
    }

    _g1c(_g0c()); _g1c(_g0c()); _g1c(_g0c());
    for (ch = 0; ch < xm_channel_count; ++ch) {
        if (xm_inst[ch] != 0xffff) {
            if (!(xm_instruments[xm_inst[ch]]->vol_type & 1)) {
                if (xm_env[ch].key_off) {
                    xm_vol[ch] = 0;
                    mixer_channel_volume[ch] = 0;
                }
            } else {
                int x0, y0, x1, y1;
                if (xm_env[ch].key_off) { _ca();
                    xm_env[ch].fadeout += xm_instruments[xm_inst[ch]]->vol_fadeout;
                    if (xm_env[ch].fadeout >= 0x8000)
                        xm_env[ch].fadeout = 0x8000;
                }
                { int _tv = xm_temp_vol[ch]; vol_tmp = (unsigned char)(_tv == -1 ? xm_vol[ch] : _tv); }
                x0 = ((struct XmInstrumentData **)(_cb(), xm_instruments))[(_nop(), xm_inst[ch])]->vol_points[(_cd(), xm_env[ch].vol_point)].x;
                y0 = xm_instruments[xm_inst[ch]]->vol_points[xm_env[ch].vol_point].y;
                x1 = xm_instruments[xm_inst[ch]]->vol_points[xm_env[ch].vol_point + 1].x;
                y1 = xm_instruments[xm_inst[ch]]->vol_points[xm_env[ch].vol_point + 1].y;
                if (x1 != x0)
                    y0 = (xm_env[ch].vol_tick * y1 + (x1 - x0 - xm_env[ch].vol_tick) * y0) / (x1 - x0);
                do {
                    if (!((xm_instruments[((unsigned short *)(((int)(&xm_inst[ch])) | (_cd(), 0)))[0] + (_ca(), 0)]->vol_type & 2) && !xm_env[ch].key_off
                          && xm_env[ch].vol_point == xm_instruments[xm_inst[ch]]->vol_sustain_point)) {
                        if (++xm_env[ch].vol_tick >= x1 - x0) {
                            if (xm_instruments[xm_inst[ch]]->vol_type & 4) {
                                ((struct XmEnvState *)(((int)(&xm_env[ch])) | (_cd(), 0)))->vol_tick = 0;
                                if (++xm_env[ch].vol_point >= xm_instruments[xm_inst[ch]]->vol_loop_end)
                                    { int _k = xm_inst[ch]; xm_env[(_ca(), ch)].vol_point = ((unsigned char *)(((int)(&xm_instruments[_k]->vol_loop_start)) | (_uc_i(_k), _m_d(), 0)))[0]; }
                            } else {
                                if (++xm_env[ch].vol_point >= xm_instruments[xm_inst[ch]]->vol_point_count) {
                                    xm_env[ch].vol_point -= 1;
                                    xm_env[ch].vol_tick -= 1;
                                } else {
                                    xm_env[ch].vol_tick = 0;
                                }
                            }
                        }
                    }
                    if (xm_env[ch].vol_skip)
                        xm_env[ch].vol_skip -= 1;
                } while (xm_env[ch].vol_skip);
                mixer_channel_volume[ch] = fixed_multiply(0x8000 - xm_env[ch].fadeout,
                    (((vol_tmp * y0) | (_cs(), 0)) * xm_global_volume) / 2);
            }

            if (xm_instruments[xm_inst[ch]]->pan_type & 1) {
                int x0, y0, x1, y1, val;
                pan_tmp = xm_pan[ch];
                x0 = xm_instruments[(xm_inst[ch] | (_cb(), 0))]->pan_points[xm_env[ch].pan_point].x;
                { struct XmInstrumentData *_in = (struct XmInstrumentData *)_pd_ip(xm_instruments[xm_inst[ch]]); _k_b(); y0 = _in->pan_points[x1 = xm_env[ch].pan_point].y; _ub_i(x1); _cbs(); }
                x1 = xm_instruments[xm_inst[ch]]->pan_points[xm_env[ch].pan_point + 1].x;
                y1 = xm_instruments[xm_inst[ch]]->pan_points[xm_env[ch].pan_point + 1].y;
                if (x1 != x0)
                    val = (xm_env[ch].pan_tick * y1 + (x1 - x0 - xm_env[ch].pan_tick) * y0) / (x1 - x0);
                else
                    val = y0;
                do {
                    if (!(((_cd(), xm_instruments)[xm_inst[ch]]->pan_type & 2) && !xm_env[ch].key_off
                          && xm_env[ch].pan_point == xm_instruments[xm_inst[ch]]->pan_sustain_point)) {
                        if (++xm_env[ch].pan_tick >= x1 - x0) {
                            if (xm_instruments[(xm_inst[ch] | (_cd(), 0))]->pan_type & 4) {
                                ((struct XmEnvState *)(((int)(&xm_env[ch])) | (_cc(), 0)))->pan_tick = 0;
                                if (((unsigned char *)(((int)(&xm_instruments[xm_inst[ch]]->pan_loop_end)) | (_cd(), 0)))[0] <= ++xm_env[ch].pan_point)
                                    { int _v = xm_instruments[xm_inst[ch]]->pan_loop_start; ((struct XmEnvState *)(((int)(&xm_env[ch])) | (_m_c(), 0)))->pan_point = _v; _ua_i(_v); }
                            } else {
                                if (++xm_env[ch].pan_point >= xm_instruments[((unsigned short *)(((int)(&xm_inst[ch])) | (_cd(), 0)))[0]]->pan_point_count) {
                                    xm_env[ch].pan_point -= 1;
                                    xm_env[ch].pan_tick -= 1;
                                } else {
                                    xm_env[ch].pan_tick = 0;
                                }
                            }
                        }
                    }
                    if (xm_env[ch].pan_skip)
                        xm_env[ch].pan_skip -= 1;
                } while (xm_env[ch].pan_skip);
                {
                    dp = (signed char)pan_tmp - 128;
                    if (dp <= 0) dp = -dp;
                    mixer_channel_pan[ch] = (pan_tmp + (((128 - dp) * (32 - val)) / 32)) << 8;
                }
            }

            if (xm_instruments[xm_inst[ch]]->vib_depth && xm_instruments[xm_inst[ch]]->vib_rate) {
                int base_period;
                if (xm_instruments[xm_inst[ch]]->vib_sweep > xm_env[ch].vib_sweep_pos)
                    xm_env[ch].vib_sweep_pos++;
                if (xm_temp_period[ch] == -1)
                    base_period = ((int *)(((int)(&xm_period[ch])) | (_cb(), 0)))[0];
                else
                    base_period = xm_temp_period[ch];
                switch (xm_instruments[xm_inst[ch]]->vib_type & 3) {
                case 0:
                    delta = (tracker_vibrato_table[xm_env[ch].vib_pos] * xm_instruments[xm_inst[ch]]->vib_depth) >> 8;
                    break;
                case 1:
                    delta = (tracker_vibrato_table[xm_env[ch].vib_pos + (_cc(), 0)] >= 0)
                            ? xm_instruments[xm_inst[ch]]->vib_depth
                            : -xm_instruments[xm_inst[ch]]->vib_depth;
                    break;
                case 2:
                    delta = (xm_instruments[xm_inst[ch]]->vib_depth * (32 - xm_env[ch].vib_pos)) >> 5;
                    break;
                case 3:
                    { struct XmInstrumentData *_in = xm_instruments[xm_inst[ch]]; int _d = _in->vib_depth; _u_ip_a(_in); delta = ((xm_env[ch].vib_pos - 32) * _d) >> 5; }
                    break;
                }
                xm_env[ch].vib_pos += xm_instruments[(xm_inst[ch] | (_cc(), 0))]->vib_rate >> 2;
                if (xm_env[ch].vib_pos >= 0x40)
                    xm_env[ch].vib_pos -= 0x40;
                mixer_channel_pitch[ch] = tracker_period_to_rate(
                    base_period + (xm_instruments[xm_inst[ch] | (_ca(), 0)]->vib_sweep > 0
                        ? (delta * xm_env[ch].vib_sweep_pos) / ((unsigned char *)(((int)(&xm_instruments[xm_inst[ch]]->vib_sweep)) | (_cc(), 0)))[0]
                        : delta));
                _g1c(_g0c());
            }
        }
    }

    xm_pattern_delay = 1;
    xm_tick_counter--;

}

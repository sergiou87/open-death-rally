#include <string.h>
#include "dpmi.h"
#include "drally.h"
#include "music.h"
#include "soundcfg.h"
#include "drvpool.h"
#include "fixed.h"
#include "dma.h"
#include "network.h"

struct XmHeader *load_xm_header(int activate, const char *entry,
                                unsigned *file_size, unsigned *sample_count)
{
    struct XmHeader *header = load_music_entry(entry, 1);
    unsigned char *cursor;
    int pattern, instrument;

    if (strncmp(header->signature, "Extended Module: ", 17))
        driver_fatal_error(0x28, entry);
    if (header->end_marker != 0x1a)
        driver_fatal_error(0x28, entry);
    if (header->version < 0x104)
        driver_fatal_error(0x28, entry);
    if (activate) {
        if (header->order_count == 0)
            driver_fatal_error(0x29, entry);
        if (header->pattern_count == 0)
            driver_fatal_error(0x29, entry);
        header->end_marker = 0;
        xm_module_name = header->name;
    }
    *file_size = music_entry_size(entry);
    if (activate) {
        *sample_count = 0;
        cursor = (unsigned char *)&header->header_size + header->header_size;
        for (pattern = 0; pattern < header->pattern_count; ++pattern) {
            struct XmPatternHeader *current = (struct XmPatternHeader *)cursor;
            unsigned size = current->header_size;
            unsigned packed = current->packed_size;
            cursor += size;
            cursor += packed;
        }
        for (instrument = 0; instrument < header->instrument_count; ++instrument) {
            struct XmInstrumentHeader *current = (struct XmInstrumentHeader *)cursor;
            int samples = current->sample_count;
            unsigned stride = current->sample_header_size;
            unsigned bytes = 0;

            *sample_count += samples;
            cursor += current->header_size;
            while (samples--) {
                bytes += ((struct XmSampleHeader *)cursor)->length;
                cursor += stride;
            }
            cursor += bytes;
        }
    } else {
        *sample_count = header->instrument_count;
    }
    return header;
}

void touch_mode(int x);
#pragma aux touch_mode = "" parm nomemory [eax] modify exact [esi];
void touch_ptr_edx(unsigned char *p);
#pragma aux touch_ptr_edx = "" parm nomemory [edx] modify exact [esi];
int as_edx(int x);
#pragma aux as_edx = "" parm nomemory [edx] value [edx] modify exact [edx];
unsigned char id_bh(unsigned char x);
#pragma aux id_bh = "" parm nomemory [bh] value [bh] modify exact [bh];
unsigned char id_cl(unsigned char x);
#pragma aux id_cl = "" parm nomemory [cl] value [cl] modify exact [cl];
unsigned id_eax(unsigned x);
#pragma aux id_eax = "" parm nomemory [eax] value [eax] modify exact [eax];
void sink_eax(unsigned x);
#pragma aux sink_eax = "" parm nomemory [eax] modify exact [eax];
void decode_delta_samples(void *buffer, int length, unsigned char wide)
{
    int i;
    if (!wide) {
        unsigned char *samples = buffer;
        unsigned char total;
        for (total = 0, i = 0; i < length; ++i) {
            total += samples[i];
            samples[i] = total ^ 0x80;
        }
    } else {
        unsigned short *samples = buffer;
        unsigned short total;
        unsigned short value;
        for (total = 0, i = 0; i < length / 2; ++i) {
            value = samples[i] + total;
            total = value;
            samples[i] = value;
        }
    }
}
void load_xm_sample(int mode, unsigned char *data, const struct XmSampleHeader *header,
                    unsigned index, int empty)
{
    unsigned char flags;
    unsigned char saved_mode;
    unsigned char *loop_end;
    unsigned char *end;
    unsigned char *loop_start;
    unsigned rate;
    int adj;
    unsigned vals;
    short s0;
    unsigned char b_one;
    unsigned char b0;
    unsigned ret;
    unsigned char b1;
    short s1;
    unsigned char b2;
    unsigned char b3;
    short s2;
    unsigned char b4;
    short s3;
    short s4;
    short s5;
    unsigned char b5;
    unsigned char b6;
    short s6;
    short s7;
    if (empty) {
        append_sample_storage(empty_xm_sample, empty_xm_sample + 3,
                              empty_xm_sample, empty_xm_sample + 3, 0);
        if (!mode) {
            ((int *)sample_storage_values)[index + 1] = 0;
            ((int *)sample_storage_aux)[index + 1] = 0;
        }
        return;
    }
    touch_mode(mode);
    flags = ((header->type & 0x10) >> 2) | (header->type & 3);
    adj = as_edx((flags & 4) != 0) + 1;
    end = data + header->length - adj;
    loop_start = data + header->loop_start - (((flags & 4) != 0) + 1);
    touch_ptr_edx(loop_start);
    loop_end = loop_start + header->loop_length;
    if (!header->loop_length)
        flags &= ~3;
    decode_delta_samples(data, header->length, (flags & 4) != 0);
    if (flags & 3)
        end = loop_end = (int)end < (int)loop_end ? end : loop_end;
    if (!mode) {
        b_one = id_bh(1);
        saved_mode = id_cl(music_linear_slides);
        vals = id_eax((unsigned)sample_storage_values);
        music_linear_slides = b_one;
        ((int *)vals)[index + 1] = header->volume << 10;
        rate = tracker_period_to_rate(
            tracker_note_to_period((unsigned char)(header->relative_note + 49), header->fine));
        s0 = saved_mode; saved_mode = (unsigned char)s0;
        b0 = id_cl(saved_mode); saved_mode = b0;
        b1 = id_cl(saved_mode); saved_mode = b1;
        s1 = saved_mode; saved_mode = (unsigned char)s1;
        b2 = id_cl(saved_mode); saved_mode = b2;
        b3 = id_cl(saved_mode); saved_mode = b3;
        s2 = saved_mode; saved_mode = (unsigned char)s2;
        b4 = id_cl(saved_mode); saved_mode = b4;
        s3 = saved_mode; saved_mode = (unsigned char)s3;
        s4 = saved_mode; saved_mode = (unsigned char)s4;
        s5 = saved_mode; saved_mode = (unsigned char)s5;
        b5 = id_cl(saved_mode); saved_mode = b5;
        b6 = id_cl(saved_mode); saved_mode = b6;
        s6 = saved_mode; saved_mode = (unsigned char)s6;
        s7 = saved_mode; saved_mode = (unsigned char)s7;
        music_linear_slides = saved_mode;
        ((unsigned *)sample_storage_aux)[index + 1] = rate;
    }
    ret = append_sample_storage(data, end, loop_start, loop_end, flags);
    sink_eax(ret);
}

int to_eax_i0(int v);
#pragma aux to_eax_i0 = "" parm nomemory [eax] value [eax] modify nomemory exact [];
unsigned to_edi_u0(unsigned v);
#pragma aux to_edi_u0 = "" parm nomemory [edi] value [edi] modify nomemory exact [];
unsigned short *p_u16_eax_noall(unsigned short *v);
#pragma aux p_u16_eax_noall = "" parm nomemory [eax] value [eax] modify nomemory exact [ecx edx esi edi];
unsigned short *p_u16_ecx1(unsigned short *v);
#pragma aux p_u16_ecx1 = "" parm nomemory [ecx] value [ecx] modify nomemory exact [ecx];
unsigned short to_si1(unsigned short v);
#pragma aux to_si1 = "" parm nomemory [si] value [si] modify nomemory exact [si];
unsigned to_esi(unsigned v);
#pragma aux to_esi = "" parm nomemory [esi] value [esi] modify nomemory exact [esi];
int gen_eax(void);
#pragma aux gen_eax = "" parm nomemory [] value [eax] modify exact [eax];
void sink_eax(int v);
extern unsigned short xm_order_count, xm_restart_position, xm_flags;
extern int xm_channel_count, xm_pattern_count, xm_instrument_count;
extern unsigned char *xm_orders;
extern unsigned char **xm_patterns;
extern unsigned short *xm_pattern_rows;
extern struct XmSampleHeader **xm_samples;
extern struct XmInstrumentHeader **xm_instruments;
extern unsigned short *xm_instrument_first_sample;
extern unsigned char xm_instrument_present[256];
int load_xm_instruments(int activate, struct XmHeader *header, unsigned file_size)
{
    unsigned char *limit;
    unsigned char *cursor;
    unsigned char *data;
    unsigned size;
    int sample_total;
    unsigned packed;
    unsigned char *current;
    unsigned char *end;
    int sample_index;
    int samples;
    int pattern;
    unsigned stride;
    unsigned bytes;
    int index;
    limit = (unsigned char *)header + file_size - 1;
    cursor = (unsigned char *)&header->header_size;
    if (activate) {
        sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax());
        sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax());
        sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax());
        xm_music_data = initialize_driver_pool(0x10000, 1);
        xm_order_count = header->order_count;
        xm_restart_position = header->restart_position;
        xm_channel_count = (unsigned char)header->channel_count;
        xm_pattern_count = header->pattern_count;
        xm_instrument_count = header->instrument_count;
        xm_flags = header->flags;
        music_linear_slides = (xm_flags & 1) != 0;
        xm_initial_speed = header->initial_speed;
        xm_initial_tempo = header->initial_tempo;
        xm_orders = header->orders;
        pattern = to_eax_i0(xm_pattern_count * 4);
        size = to_edi_u0(header->header_size);
        xm_patterns = allocate_driver_pool(pattern);
        cursor += size;
        {
            unsigned short *rtmp = allocate_driver_pool(xm_pattern_count * 2);
            int pcnt = xm_pattern_count;
            xm_pattern_rows = p_u16_eax_noall(rtmp);
            pattern = 0;
            if (pcnt > 0) {
                do {
                    unsigned short *rows = p_u16_ecx1(xm_pattern_rows);
                    unsigned char **pats;
                    unsigned pk;
                    rows[pattern] = to_si1(((struct XmPatternHeader *)cursor)->row_count);
                    pats = xm_patterns;
                    pk = ((struct XmPatternHeader *)cursor)->packed_size;
                    size = ((struct XmPatternHeader *)cursor)->header_size;
                    cursor += size;
                    pats[pattern] = cursor;
                    cursor += pk;
                    ++pattern;
                } while (pattern < xm_pattern_count);
            }
        }
        sink_eax(gen_eax()); sink_eax(gen_eax());
        sample_total = 0;
    } else {
        cursor += header->header_size;
        for (pattern = 0; pattern < header->pattern_count; ++pattern) {
            size = ((struct XmPatternHeader *)cursor)->header_size;
            packed = ((struct XmPatternHeader *)cursor)->packed_size;
            cursor += size;
            cursor += packed;
        }
        sample_total = header->instrument_count;
        sink_eax(gen_eax()); sink_eax(gen_eax());
    }
    data = cursor;
    for (index = 0; index < header->instrument_count; ++index) {
        stride = ((struct XmInstrumentHeader *)data)->sample_header_size;
        samples = ((struct XmInstrumentHeader *)data)->sample_count;
        bytes = 0;
        if (activate)
            sample_total += samples;
        data += ((struct XmInstrumentHeader *)data)->header_size;
        end = data + stride * samples;
        if (limit > end)
            limit = end;
        while (samples--) {
            unsigned l = to_esi(((struct XmSampleHeader *)data)->length);
            data += stride;
            bytes += l;
        }
        data += bytes;
    }
    if (activate) {
        xm_samples = allocate_driver_pool(sample_total * 4);
        xm_instruments = allocate_driver_pool(xm_instrument_count * 4);
        xm_instrument_first_sample = allocate_driver_pool(xm_instrument_count * 2);
        for (index = 0; index < 256; ++index)
            xm_instrument_present[index] = 0;
    }
    if (activate)
        sample_index = 0;
    current = cursor;
    for (sample_total = 0; sample_total < header->instrument_count; ++sample_total) {
        stride = ((struct XmInstrumentHeader *)current)->sample_header_size;
        samples = ((struct XmInstrumentHeader *)current)->sample_count;
        bytes = 0;
        if (activate) {
            if (!samples) {
                xm_instruments[sample_total] = 0;
                xm_instrument_present[sample_total] = 0;
            } else {
                xm_instruments[sample_total] = allocate_driver_pool(0xf5);
                memcpy(xm_instruments[sample_total], current, 0xf5);
                xm_instrument_present[sample_total] = 1;
            }
            xm_instrument_first_sample[sample_total] = sample_index;
        }
        current += ((struct XmInstrumentHeader *)current)->header_size;
        end = current + stride * samples;
        if (!activate)
            load_xm_sample(activate, end + bytes, (struct XmSampleHeader *)current,
                           sample_total, samples <= 0);
        while (samples--) {
            if (activate) {
                xm_samples[sample_index] = allocate_driver_pool(0x28);
                memcpy(xm_samples[sample_index], current, 0x28);
                load_xm_sample(activate, end + bytes, (struct XmSampleHeader *)current,
                               sample_index, 0);
            }
            packed = ((struct XmSampleHeader *)current)->length;
            bytes += packed;
            current += stride;
            if (activate)
                ++sample_index;
        }
        current += bytes;
    }
    sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax()); sink_eax(gen_eax());
    heap_resize(header, limit - (unsigned char *)header);
    if (activate) {
        finish_driver_pool();
        return xm_channel_count;
    }
    return 0;
}

void start_xm_music(void)
{
    int channel;
    if (sound_device && sound_output_ready && !music_loaded && music_module_storage) {
        xm_start_pending = 1;
        xm_position_request = -1;
        xm_speed = xm_initial_speed;
        xm_global_volume = 64;
        xm_tempo = xm_initial_tempo;
        mixer_tick_period = 31250 / xm_tempo;
        for (channel = 0; channel < 32; ++channel)
            mixer_channel_pan[channel] = MIXER_PAN_CENTER;
        set_mixer_callback_a(update_xm_music);
        activate_mixer_device();
        music_paused = 0;
        music_loaded = 1;
        while (xm_start_pending == 1) {
        }
    }
}

void release_xm_music(void)
{
    heap_free(xm_music_data);
}

int read_xm_position(void)
{
    if (sound_device && sound_output_ready && xm_current_order)
        return (((xm_current_order - 1) & 255) << 8) | (xm_current_row & 255);
    return -1;
}

unsigned char request_music_position_b(unsigned position)
{
    if (sound_device && sound_output_ready) {
        xm_position_request = position;
        return 1;
    }
    return 0;
}

#include <string.h>
#include "dpmi.h"
#include "drally.h"
#include "music.h"
#include "soundcfg.h"
#include "drvpool.h"
#include "fixed.h"
#include "dma.h"
#include "network.h"

unsigned _s3_ebx(unsigned x);
#pragma aux _s3_ebx = "" parm nomemory [ebx] value [ebx] modify nomemory exact [ebx];


struct S3mHeader *load_s3m_header(int activate, const char *entry,
                                 unsigned *file_size, unsigned *instrument_count)
{
    struct S3mHeader *header = load_music_entry(entry, 1);

    if (strncmp(header->signature, "SCRM", 4))
        driver_fatal_error(0x28, entry);
    if (activate) {
        if (header->orders[0] == 255)
            driver_fatal_error(0x29, entry);
        s3m_module = header;
    }
    *file_size = music_entry_size(entry);
    *instrument_count = header->instrument_count;
    return header;
}

#ifdef __WATCOMC__
unsigned scale_s3m_rate(int speed, int period);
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
    parm [ecx] [ebx] value [eax] modify [ebx edx];
#else
#include <stdint.h>

static unsigned scale_s3m_rate(int speed, int period)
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
void load_s3m_instrument(int activate, const unsigned char *module, unsigned offset,
                         unsigned index)
{
    const struct S3mInstrument *instrument = (const struct S3mInstrument *)(module + offset);
    const unsigned char *sample;
    const unsigned char *start;
    const unsigned char *loop_end;
    const unsigned char *loop_start;
    const unsigned char *end;
    unsigned char flags;
    sample = module + (_s3_ebx(instrument->segment) << 4);
    start = sample;
    loop_start = sample + instrument->loop_start - 1;
    end = sample + instrument->length - 1;
    loop_end = sample + instrument->loop_end - 1;
    flags = instrument->flags & 1;
    if (flags & 3) {
        if ((int)end >= (int)loop_end)
            end = loop_end;
        loop_end = end;
    }
    if (activate) {
        s3m_instrument_volumes[index + 1] = instrument->volume;
        s3m_instrument_rates[index + 1] = instrument->c2_speed;
        ((int *)sample_storage_values)[index + 1] = 0;
        ((int *)sample_storage_aux)[index + 1] = 0;
    } else {
        ((int *)sample_storage_values)[index + 1] = instrument->volume << 10;
        ((int *)sample_storage_aux)[index + 1] = scale_s3m_rate(instrument->c2_speed, 1740);
    }
    append_sample_storage(start, end, loop_start, loop_end, flags);
}

int load_s3m_instruments(int activate, struct S3mHeader *header, unsigned file_size)
{
    int instrument_count;
    unsigned char *limit = (unsigned char *)header + file_size - 1;
    unsigned char *last_pattern = (unsigned char *)header;
    unsigned char *orders;
    unsigned short *instruments;
    unsigned short *patterns;
    unsigned char *data;
    int channel_count = 0;
    int index;

    orders = header->orders;
    if (activate) {
        s3m_music_data = initialize_driver_pool(0x8000, 1);
        instrument_count = header->instrument_count;
        s3m_order_count = header->order_count;
        s3m_pattern_count = header->pattern_count;
        s3m_channel_settings = header->channel_settings;
        if (header->pan_table == 0xfc)
            s3m_panning_table = orders + s3m_order_count + instrument_count * 2 + s3m_pattern_count * 2;
        else
            s3m_panning_table = 0;
        for (index = 0; index != 32; ++index)
            if (s3m_channel_settings[index] <= 15)
                ++channel_count;
        s3m_instrument_volumes = allocate_driver_pool(instrument_count + 1);
        s3m_instrument_rates = allocate_driver_pool(instrument_count * 4 + 4);
        s3m_orders = header->orders;
        s3m_patterns = allocate_driver_pool(s3m_pattern_count * 4);
        instruments = (unsigned short *)(s3m_orders + s3m_order_count);
        patterns = instruments + instrument_count;
        for (index = 0; index < s3m_pattern_count; ++index) {
            s3m_patterns[index] = (unsigned char *)header + (((unsigned)patterns[index] << 4) + 2);
            if (last_pattern < s3m_patterns[index])
                last_pattern = s3m_patterns[index];
        }
    } else {
        instrument_count = header->instrument_count;
        instruments = (unsigned short *)(orders + header->order_count);
    }

    for (index = 0; index < instrument_count; ++index) {
        const struct S3mInstrument *instrument =
            (const struct S3mInstrument *)((unsigned char *)header + ((unsigned)instruments[index] << 4));
        data = (unsigned char *)header + ((unsigned)instrument->segment << 4);
        if (data < limit && data > last_pattern)
            limit = data;
    }
    for (index = 0; index < instrument_count; ++index)
        load_s3m_instrument(activate, (unsigned char *)header, (unsigned)instruments[index] << 4, index);
    heap_resize(header, limit - (unsigned char *)header);
    if (activate) {
        finish_driver_pool();
        return channel_count;
    }
    return 0;
}

void start_s3m_music(void)
{
    int channel, used = 0;
    if (sound_device && sound_output_ready && !music_loaded && music_module_storage) {
        const struct S3mHeader *header;
        unsigned char speed;
        s3m_start_pending = 1;
        header = music_module_storage;
        s3m_global_volume = header->global_volume;
        speed = header->initial_speed;
        s3m_tempo = header->initial_tempo;
        s3m_speed = speed;
        mixer_tick_period = 31250 / s3m_tempo;
        for (channel = 0; channel < 32; ++channel) {
            if (s3m_channel_settings[channel] <= 15) {
                if (s3m_channel_settings[channel] <= 7)
                    mixer_channel_pan[used] = 0x3000;
                else
                    mixer_channel_pan[used] = 0xc000;
                if (s3m_panning_table && (s3m_panning_table[channel] & 32))
                    mixer_channel_pan[used] = (s3m_panning_table[channel] & 15) << 12;
                s3m_channel_map[channel] = used++;
            } else {
                s3m_channel_map[channel] = 255;
            }
        }
        while (used < 32)
            mixer_channel_pan[used++] = MIXER_PAN_CENTER;
        for (channel = 0; channel < 32; ++channel)
            mixer_backups.sample_ids[channel] = -1;
        set_mixer_callback_a(update_s3m_music);
        activate_mixer_device();
        music_paused = 0;
        music_loaded = 1;
        while (s3m_start_pending == 1) {
        }
    }
}

void release_s3m_music(void)
{
    heap_free(s3m_music_data);
}

int read_s3m_position(void)
{
    if (sound_device && sound_output_ready && s3m_current_order)
        return (((s3m_current_order - 1) & 255) << 8) | (s3m_current_row & 255);
    return -1;
}

unsigned char request_music_position_a(unsigned position)
{
    if (sound_device && sound_output_ready) {
        s3m_position_request = position;
        return 1;
    }
    return 0;
}

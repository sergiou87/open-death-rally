#ifndef MUSIC_H
#define MUSIC_H

#pragma pack(push, 1)
struct S3mHeader {
    unsigned char name[28];
    unsigned char end_marker, type;
    unsigned short reserved;
    unsigned short order_count, instrument_count, pattern_count;
    unsigned short flags, tracker_version, sample_format;
    char signature[4];
    unsigned char global_volume, initial_speed, initial_tempo, master_volume;
    unsigned char ultraclick, pan_table;
    unsigned char reserved2[8];
    unsigned short special;
    unsigned char channel_settings[32];
    unsigned char orders[1];
};
struct S3mInstrument {
    unsigned char type, filename[12], segment_high;
    unsigned short segment;
    unsigned length, loop_start, loop_end;
    unsigned char volume, reserved, packing, flags;
    unsigned c2_speed;
    unsigned char reserved2[12], name[28];
    char signature[4];
};
struct XmHeader {
    char signature[17], name[20];
    unsigned char end_marker;
    char tracker_name[20];
    unsigned short version;
    unsigned header_size;
    unsigned short order_count, restart_position, channel_count, pattern_count;
    unsigned short instrument_count, flags, initial_speed, initial_tempo;
    unsigned char orders[256];
};
struct XmPatternHeader {
    unsigned header_size;
    unsigned char packing_type;
    unsigned short row_count, packed_size;
};
struct XmInstrumentHeader {
    unsigned header_size;
    char name[22];
    unsigned char type;
    unsigned short sample_count;
    unsigned sample_header_size;
};
struct XmSampleHeader {
    unsigned length, loop_start, loop_length;
    unsigned char volume;
    signed char fine;
    unsigned char type, pan;
    signed char relative_note;
    unsigned char reserved;
    char name[22];
};
#pragma pack(pop)

extern struct S3mHeader *s3m_module;
struct S3mHeader *load_s3m_header(int activate, const char *entry,
                                 unsigned *file_size, unsigned *instrument_count);
extern char *xm_module_name;
struct XmHeader *load_xm_header(int activate, const char *entry,
                                unsigned *file_size, unsigned *sample_count);
void load_xm_sample(int mode, unsigned char *data, const struct XmSampleHeader *header,
                    unsigned index, int empty);
extern unsigned char empty_xm_sample[4];
extern unsigned short tracker_period_table[768];
extern unsigned short tracker_amiga_periods[120];
extern short tracker_vibrato_table[64];
extern unsigned short s3m_base_periods[12], s3m_finetune_rates[16];
extern short s3m_vibrato_table[64];
int tracker_note_to_period(unsigned char note, signed char fine);
#pragma aux tracker_note_to_period parm [eax] [edx];
unsigned tracker_period_to_rate(unsigned period);
extern unsigned char *s3m_instrument_volumes;
extern unsigned *s3m_instrument_rates;
void load_s3m_instrument(int activate, const unsigned char *module, unsigned offset,
                         unsigned index);
int load_s3m_instruments(int activate, struct S3mHeader *header, unsigned file_size);
extern unsigned char *s3m_orders;
extern unsigned char **s3m_patterns;
extern unsigned short s3m_pattern_count;
extern unsigned char s3m_order_count;
extern volatile unsigned char s3m_current_order, s3m_current_row, xm_current_order, xm_current_row;
int read_s3m_position(void);
int read_xm_position(void);
extern volatile unsigned char xm_start_pending;
extern unsigned short xm_initial_speed, xm_initial_tempo;
extern unsigned char xm_speed, xm_tempo, xm_global_volume;
void update_xm_music(void);
void start_xm_music(void);
extern volatile unsigned char s3m_start_pending;
extern unsigned char s3m_speed, s3m_tempo, s3m_global_volume;
extern unsigned char *s3m_channel_settings, *s3m_panning_table;
extern unsigned char s3m_channel_map[32];
void update_s3m_music(void);
void start_s3m_music(void);

#endif

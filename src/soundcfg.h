#ifndef SOUNDCFG_H
#define SOUNDCFG_H

#define MIXER_MAX_CHANNELS          32
#define MIXER_UNITY                 0x10000
#ifndef MIXER_PAN_CENTER
#define MIXER_PAN_CENTER            0x8000
#endif

/* Sound device identifiers */
#define SOUND_DEVICE_NONE           0x00
#define SOUND_DEVICE_PC_SPEAKER     0x01
#define SOUND_DEVICE_LPT_DAC        0x02
#define SOUND_DEVICE_SB_AUTODETECT  0x10
#define SOUND_DEVICE_SB_MONO        0x11
#define SOUND_DEVICE_SB_PRO         0x12
#define SOUND_DEVICE_SB16           0x13
#define SOUND_DEVICE_SB_COMPAT      0x18
#define SOUND_DEVICE_SB_COMPAT_MONO 0x19
#define SOUND_DEVICE_SB_COMPAT_PRO  0x1a
#define SOUND_DEVICE_GUS            0x20
#define SOUND_DEVICE_GUS_SOFTWARE   0x21

/* Music module formats */
#define MUSIC_FORMAT_NONE           0
#define MUSIC_FORMAT_S3M            1
#define MUSIC_FORMAT_XM             2

extern char sound_card_menu_separator[], sound_card_menu_heading[];
extern char sound_card_menu_choices[6][32];
extern char sound_setup_choice_prompt[];
extern char sound_port_menu_separator[], sound_port_menu_heading[];
extern char sound_port_menu_choices[6][32];
extern char sound_irq_menu_separator[], sound_irq_menu_heading[];
extern char sound_irq_menu_choices[6][32];
extern char sound_dma_menu_separator[], sound_dma_menu_heading[];
extern char sound_dma_menu_choices[3][32];

extern unsigned char sound_device;
extern unsigned short sound_port;
extern unsigned char sound_irq;
extern unsigned char sound_dma;
extern unsigned short sound_rate;
extern unsigned char sound_quality_level;
extern unsigned char soft_interpolation_enabled;

unsigned char get_sound_device(void);
unsigned short get_sound_port(void);
unsigned char get_sound_irq(void);
unsigned char get_sound_dma(void);
void set_sound_rate(unsigned short rate);
void set_sound_option(unsigned char option);
int set_sound_toggle(unsigned char enabled);
void configure_sound(unsigned char device, unsigned short port, unsigned char irq, unsigned char dma);
void check_sound_debug_environment(void);
void cycle_sound_debug_palette(void);
unsigned char detect_sound_device(unsigned char device, unsigned short port,
                                 unsigned char irq, unsigned char dma);
unsigned char detect_gus_environment(unsigned char *device, unsigned short *port,
                                     unsigned char *irq, unsigned char *dma);
int detect_sb_environment(unsigned char *device, unsigned short *port,
                           unsigned char *irq, unsigned char *dma);
void detect_sound_configuration(unsigned char *device, unsigned short *port,
                                unsigned char *irq, unsigned char *dma);
unsigned char apply_sound_device(unsigned char device, unsigned short port,
                                  unsigned char irq, unsigned char dma);
unsigned encode_word_sample_address(unsigned address);
extern unsigned char music_linear_slides;
unsigned char quantize_music_pan(unsigned position);

extern unsigned char sound_output_ready;
extern unsigned char music_loaded;
extern unsigned char music_paused;
extern void (*mixer_callback_a)(void);
extern void (*mixer_callback_b)(void);
extern unsigned s3m_position_request;
extern unsigned xm_position_request;
extern void *s3m_music_data;
extern void *xm_music_data;

void pause_mixer(void);
void resume_mixer(void);
void pause_music(void);
void resume_music(void);
void set_mixer_callback_a(void (*callback)(void));
void set_mixer_callback_b(void (*callback)(void));
void sound_noop_callback(void);
unsigned char request_music_position_a(unsigned position);
unsigned char request_music_position_b(unsigned position);
extern unsigned music_format;
extern void *music_module_storage;
unsigned char request_music_position(unsigned position);
unsigned char set_music_position(unsigned position);
int read_music_position(void);
int get_music_position(void);
void stop_audio_updates(void);
unsigned get_sample_bank_size(void);
extern unsigned short gus_output_rate;
unsigned short get_mixer_output_rate(void);
unsigned get_mixer_channel_position(unsigned char voice);
unsigned get_software_mixer_position(unsigned voice);
void service_gus_channels(void);
extern unsigned char *soft_history_a[32];
extern unsigned char soft_history_flags[32];
void release_s3m_music(void);
void release_xm_music(void);

extern unsigned char sample_states_ready;
#pragma pack(push, 1)
struct SampleState {
    unsigned short channel;
    unsigned sample;
    int mode, volume, pitch;
    unsigned char pan, active, stop_requested;
    unsigned position;
    unsigned char voice;
    unsigned base_pitch;
    unsigned short saved_channel;
    unsigned char saved_pan;
};
#pragma pack(pop)
extern struct SampleState *sample_states;
extern int *sample_states_aux;
extern int sample_states_count;
extern unsigned char sample_state_channels;
extern unsigned char sample_state_voice_map[];
extern int sample_state_free_voices;
void initialize_sample_states(unsigned short capacity);
void update_sample_states(void);
struct SampleState *queue_sound_effect(unsigned char channel, unsigned sample,
                                       int mode, int volume, int pitch, unsigned char pan);
extern unsigned char sound_service_active;
void release_sample_states(void);
void sort_sample_state_indices(int first, int last);
void start_sound_playback(void);
void stop_sound_service(void);
void deactivate_sound_service(void);
void activate_sound_service(void);
void write_opl_register(unsigned short register_value, unsigned short port);
void reset_adlib(void);
void write_sb_dsp_command(unsigned char command);
unsigned char read_sb_dsp(void);
unsigned short get_sb_dsp_version(void);
void configure_sb_stereo(void);
void configure_sb_ports(unsigned short base, unsigned char irq, unsigned char dma);
#pragma aux configure_sb_ports parm [eax] [ebx] [ecx] modify [eax];
void reset_sb_dsp(void);
void install_sb_irq(void (*handler)(void));
void restore_sb_irq(void);
void sb_irq_handler(void);
void sb_stream_tick(void);
extern unsigned short sb_dsp_version, sb_time_constant;
extern int sb_frame_samples, sb_buffer_bytes;
extern unsigned sb_dma_buffer_size, sb_dsp_block_size;
extern unsigned char sb_stereo;
extern unsigned char *sb_dma_buffer_address, *sb_current_pointer;
void gus_set_current_address(unsigned address);
void gus_set_start_address(unsigned address);
void gus_set_end_address(unsigned address);
void gus_set_pan(unsigned char pan);
void gus_set_frequency(unsigned short frequency);
void gus_ramp_volume(unsigned short volume);
unsigned gus_get_current_address(unsigned char voice);
unsigned gus_get_relative_position(unsigned voice);
void gus_stop_voice(void);
void gus_wait_7_reads(void);
void gus_wait_70_reads(void);
void gus_finish_irq_setup(void);
extern void *gus_stream_buffer;
extern unsigned gus_stream_size;
extern int gus_stream_phase, gus_stream_delay;
void gus_stream_tick(void);
unsigned char gus_read_dram(unsigned address);
void gus_write_dram(unsigned address, unsigned char value);
unsigned probe_gus_memory(void);
void configure_gus_ports(unsigned short base, unsigned char irq, unsigned char dma);
void configure_gus_voices(unsigned char voices);
void gus_stop_all_voices(unsigned char voices);
void gus_prepare_dma(void);
void gus_configure_dma(void);
void gus_upload_dram(unsigned destination, const void *source, unsigned size);
#pragma aux gus_read_dram parm [esi] value [al] modify [eax];
#pragma aux gus_write_dram parm [edi] [eax] modify [];
#pragma aux configure_gus_ports parm [eax] [ebx] [ecx] modify [];
#pragma aux gus_stop_all_voices parm [eax] modify [];
#pragma aux gus_upload_dram parm [edi] [esi] [ecx] modify [];
#pragma aux gus_ramp_volume parm [eax] modify [];
void start_mixer_playback(void);
void stop_mixer_playback(void);
void release_mixer_device(void);
void activate_mixer_device(void);
extern int mixer_voice_scale[32];
extern int master_gain, music_gain, effects_gain;
void set_master_gain(int gain);
void set_music_gain(int gain);
void set_effects_gain(int gain);
void set_mixer_voice_scale(unsigned char voice, int scale);
/* Packed view of service/ready/offset bytes; the high byte is a signed split. */
extern int sound_state_flags;
void recompute_mixer_gains(void);
void load_music_module(unsigned first, const char *entry, unsigned third,
                       const char *samples, unsigned extra);
void load_mixer_context(unsigned char first, const char *entry, unsigned char third,
                         const char *samples, unsigned char extra);
extern unsigned char *sample_storage_base;
extern unsigned char *sample_storage_cursor;
extern void *sample_storage_aux;
void finish_sample_storage(void);
void release_sample_storage(unsigned char keep_auxiliary);
void rebuild_sample_storage(int convert_words, int halve, int first, int last);
void decode_delta_samples(void *buffer, int length, unsigned char wide);
void xor_sample_bytes(void *buffer, unsigned length, unsigned char mask);
#pragma aux xor_sample_bytes parm [edi] [ecx] [eax] modify [];
extern unsigned short mixer_sample_ids[32];
extern short mixer_sample_id_base;
extern int mixer_channel_mode[32];
extern int mixer_channel_pitch[32];
extern int mixer_channel_volume[32];
extern int mixer_channel_pan[32];
extern unsigned char mixer_channel_flags[32];
struct MixerSample;
extern struct MixerSample *mixer_channel_sample[32];
extern int mixer_channel_gain[32];
#pragma pack(push, 1)
struct MixerSample {
    unsigned char *start, *end, *loop_start, *loop_end;
    unsigned char flags;
};
#pragma pack(pop)
extern struct MixerSample **mixer_samples;
void initialize_sample_storage(unsigned bytes, int slots, unsigned char keep_metadata);
extern unsigned char sample_decode_slot;
unsigned copy_sample_padding(void *unused, unsigned unused_size, unsigned char flags);
unsigned append_sample_storage(const unsigned char *start, const unsigned char *end,
                               const unsigned char *loop_start, const unsigned char *loop_end,
                               unsigned char flags);
extern unsigned mixer_channel_count;
extern unsigned short mixer_tick_period;
void reset_mixer_channels(void);
void reset_software_mixer(void);
void build_software_mixer_tables(void);
void release_software_mixer_tables(void);
extern int soft_rate_step;
extern unsigned char *soft_work_a, *soft_work_b;
extern unsigned soft_frame_bytes;
extern int *soft_volume_table;
extern unsigned char *soft_clip_table, *soft_round_table;
extern unsigned char soft_flag_a, soft_flag_b, soft_flag_c;
extern int soft_gain;
void initialize_software_mixer(unsigned frames, unsigned char first,
                               unsigned char second, unsigned char third,
                               unsigned char low, unsigned char high);
void stop_sound_backend_01(void);
void stop_sound_backend_02(void);
void start_sound_backend_01(void);
void start_sound_backend_02(void);
void initialize_sound_backend_01(void);
void initialize_sound_backend_02(void);
void initialize_sound_backend_sb(void);
void start_sound_backend_20(unsigned mode);
void start_sound_backend_21(void);
void stop_sound_backend_sb(void);
void start_sound_backend_sb(void);
void stop_sound_backend_20(void);
void stop_sound_backend_21(void);
void enable_pc_speaker(void);
void disable_pc_speaker(void);
extern struct DosAllocation sound_dma_block;
extern void *sound_dma_buffer;
extern unsigned sound_rm_code_size;
extern int sound_pcm_frames, sound_pcm_bytes;
extern unsigned char *sound_pcm_end, *sound_pcm_mix_start, *sound_pcm_cursor;
extern unsigned sound_backend_01_rm_offset;
extern unsigned sound_backend_02_rm_offset;
void pc_speaker_irq(void);
void parallel_sound_irq(void);
extern unsigned char mixer_initialized;
extern unsigned char mixer_paused;
struct MixerBackups {
    int channel_pitch[32];
    int channel_volume[32];
    unsigned short sample_ids[32];
};
extern struct MixerBackups mixer_backups;
extern unsigned char mixer_channel_offset;
extern void *sound_sample_context;
void stop_mixer_channel(unsigned char channel);
extern void *sample_storage_values;
void update_mixer_channel(unsigned char channel, int first_scale, int second_scale, int step);

extern unsigned sample_music_format;
extern unsigned char soft_mixer_16bit;
extern short music_sample_count, effects_sample_count;

void upload_sample_storage(void);
extern unsigned char gus_sample_rate_shift;
struct XmHeader;
int load_xm_instruments(int activate, struct XmHeader *header, unsigned file_size);

#endif

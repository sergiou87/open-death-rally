/*
 * Initialized game, menu, race, input, network, and mixer _DATA globals.
 */
#pragma pack(push, 1)

/* Animation and menu flags */
int animation_frame_index = 0;
int menu_unused_slot = 0;
int discounted_repairs = 1;
int race_skip_count = 0;
int menu_chat_active = 0;
int race_menu_refresh_pending = 0;

/* Menu and shop selection state */
int menu_music_resume_pending = 0;
int racing_menu_exit = 0;
int new_game_started = 0;
int multiplayer_menu_audio_active = 0;
int shop_warning_frames = 0;
int menu_selection[4] = { 0, 0, 0, 0 };
int shop_market_available = 0;
int selected_race_class = 0;

int network_log_selection = 0;

/* Network, palette, and difficulty settings */
int multiplayer_menu_idle = 1;
int network_connected = 0;
int network_join_ready = 0;
int multiplayer_results_pending = 0;
int network_menu_ready = 0;
int menu_palette_ticks = 0;
int video_bank_kind = 0;
int modem_tone_dialing = 1;
int game_difficulty = 1;
int shop_action_state[3] = { 0, 0, 0 };

int hit_target_profile = 0;
int result_current_disqualified = 0;
int player_is_leader = 0;
int selected_track_count = 0;

#pragma pack(push, 1)
struct {
    unsigned char menu_reserved_pad[6];
    /* Menu, signup, and race award state */
    int menu_palette_selection;
    int signup_player_count;
    int text_cursor_frame;
    int text_cursor_toggle;
    int race_exit_requested;
    int race_cash_award;
    int race_bonus_award;
    int multiplayer_track_offsets[9];
    int mission_offer_chance;
    int mission_offer_limit;
    /* Race viewport, camera, cheats, and HUD state */
    unsigned char race_pad_a;
    int main_menu_intro_fade;
    int viewport_width;
    int viewport_half_width;
    int viewport_height;
    int viewport_half_height;
    int hud_panel_width;
    int horizon_view_enabled;
    int race_music_enabled;
    int race_sfx_enabled;
    int race_hud_minimized;
    int reverse_track;
    int track_decorations_enabled;
    int race_shadows_enabled;
    int player_turbo_ticks;
    int cheat_god_mode;
    int cheat_infinite_ammo;
    int cheat_infinite_turbo;
    int camera_x;
    int camera_y;
    int pickup_spawn_cooldown;
    int race_winner_finished;
    int race_frame_counter;
    int race_skid_sound_active;
    int start_light_stage;
    int start_horn_played;
    int low_health_warned;
    int critical_health_warned;
    int lap_record_announce_delay;
    int duke_taunt_played;
    int engine_sound_pitch;
    unsigned short race_pad_b;
    int network_packet_ready;
    int network_last_input_index;
    int warp_phase;
    int interlace_phase;
    int race_palette_fade_step;
    float zoom_speed;
    float zoom_angle;
    int rocket_frame;
    /* Joystick and keyboard state */
    unsigned char joystick_pad_a[3];
    unsigned char joystick_wait_active;
    unsigned char joystick_cancel_action;
    unsigned char joystick_actions[8];
    unsigned short joystick_pad_b;
    int keyvars_tail_pad[2];
    /* Network, UART, and IPX state */
    int network_port_latch;
    int ipx_socket_offset;
    int uart_type;
    unsigned short uart_pad;
    unsigned short network_peer_count;
    int network_local_id;
    int multiplayer_error;
    int ipx_payload_limit;
    int uart_transmit_fifo_size;
    int uart_modem_status;
    int uart_line_status;
    int network_sync_start;
    int ipx_broadcast_counter;
    /* Audio gain and mixer state */
    int master_gain;
    int music_gain;
    int effects_gain;
    int sample_states_ready;
    void *sample_states;
    int sample_states_count;
    int sample_state_free_voices;
    unsigned char mixer_initialized;
    unsigned char sound_service_active;
    unsigned char mixer_paused;
    unsigned char sound_output_ready;
    unsigned char mixer_channel_offset;
    unsigned char sample_state_channels;
    short mixer_sample_id_base;
    unsigned char music_loaded;
    unsigned char music_paused;
    unsigned short sound_pad;
    void *music_module_storage;
    unsigned music_format;
    void *sound_sample_context;
    unsigned sample_music_format;
    int runtime_pad;
} packed_globals = {
    { 0x10, 0x11, 0x12, 0x00, 0x00, 0x00 },
    0x1ff, 2, 0, 0, 0, 0, 0,
    { 0x24410, 0x244a0, 0x24530,
      0x26c38, 0x26cc8, 0x26d58,
      0x29460, 0x294f0, 0x29580 },
    5, 5,
    0, 1, 320, 100, 200, 100, 0, 0, 1, 1, 1, 0, 1, 1,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x28000,
    0, 0, 0, 0, 0, 0, 0.9f, 1.0f,
    0,
    { 0, 0, 0 }, 0, 0, { 1, 2, 3, 4, 5, 6, 7, 8 }, 0,
    { 0, 0 },
    0, 0,
    0, 0, 1, 0, 0, 576, 1, 0, 0, 0, 0,
    0x10000, 0x10000, 0x10000, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0
};
#pragma pack(pop)

/*
 * Initialized game, menu, race, input, network, and mixer _DATA globals.
 */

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
int shop_action_state[5] = { 0, 0, 0, 0, 0 };

int hit_target_profile = 0;
int result_current_disqualified = 0;
int player_is_leader = 0;
int selected_track_count = 0;

/* Menu, signup, and race award state */
int menu_palette_selection = 0x1ff;
int signup_player_count = 2;
int text_cursor_frame = 0;
int text_cursor_toggle = 0;
int race_exit_requested = 0;
int race_cash_award = 0;
int race_bonus_award = 0;
int multiplayer_track_offsets[9] = {
    0x24410, 0x244a0, 0x24530,
    0x26c38, 0x26cc8, 0x26d58,
    0x29460, 0x294f0, 0x29580
};
int mission_offer_chance = 5;
int mission_offer_limit = 5;

/* Race viewport, camera, cheats, and HUD state */
int main_menu_intro_fade = 1;
int viewport_width = 320;
int viewport_half_width = 100;
int viewport_height = 200;
int viewport_half_height = 100;
int hud_panel_width = 0;
int horizon_view_enabled = 0;
int race_music_enabled = 1;
int race_sfx_enabled = 1;
int race_hud_minimized = 1;
int reverse_track = 0;
int track_decorations_enabled = 1;
int race_shadows_enabled = 1;
int player_turbo_ticks = 0;
int cheat_god_mode = 0;
int cheat_infinite_ammo = 0;
int cheat_infinite_turbo = 0;
int camera_x = 0;
int camera_y = 0;
int pickup_spawn_cooldown = 0;
int race_winner_finished = 0;
int race_frame_counter = 0;
int race_skid_sound_active = 0;
int start_light_stage = 0;
int start_horn_played = 0;
int low_health_warned = 0;
int critical_health_warned = 0;
int lap_record_announce_delay = 0;
int duke_taunt_played = 0;
int engine_sound_pitch = 0x28000;
int network_packet_ready = 0;
int network_last_input_index = 0;
int warp_phase = 0;
int interlace_phase = 0;
unsigned race_palette_fade_step = 0;
float zoom_speed = 0.9f;
float zoom_angle = 1.0f;
int rocket_frame = 0;

/* Joystick and keyboard state */
unsigned char joystick_wait_active = 0;
unsigned char joystick_cancel_action = 0;
unsigned char joystick_actions[12] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };

/* Network, UART, and IPX state */
int network_port_latch = 0;
int ipx_socket_offset = 0;
int uart_type = 0;
unsigned char network_peer_count = 1;
int network_local_id = 0;
int multiplayer_error = 0;
int ipx_payload_limit = 576;
int uart_transmit_fifo_size = 1;
int uart_modem_status = 0;
int uart_line_status = 0;
unsigned network_sync_start = 0;
int ipx_broadcast_counter = 0;

/* Audio gain and mixer state */
int master_gain = 0x10000;
int music_gain = 0x10000;
int effects_gain = 0x10000;
unsigned char sample_states_ready = 0;
void *sample_states = 0;
int sample_states_count = 0;
int sample_state_free_voices = 0;
unsigned char mixer_initialized = 0;
unsigned char sound_service_active = 0;
unsigned char mixer_paused = 0;
unsigned char sound_output_ready = 0;
unsigned char mixer_channel_offset = 0;
unsigned char sample_state_channels = 0;
short mixer_sample_id_base = 0;
unsigned char music_loaded = 0;
unsigned char music_paused = 0;
void *music_module_storage = 0;
unsigned music_format = 0;
void *sound_sample_context = 0;
unsigned sample_music_format = 0;

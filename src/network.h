#ifndef NETWORK_H
#define NETWORK_H

/* 8259A PIC and 8250/16550 UART register offsets */
#define PIC_COMMAND_PORT    0x20
#define PIC_DATA_PORT       0x21
#define PIC_EOI             0x20

#define UART_IER            1   /* Interrupt Enable Register */
#define UART_IIR            2   /* Interrupt Identification Register (read) */
#define UART_FCR            2   /* FIFO Control Register (write) */
#define UART_LCR            3   /* Line Control Register */
#define UART_MCR            4   /* Modem Control Register */
#define UART_LSR            5   /* Line Status Register */
#define UART_MSR            6   /* Modem Status Register */
#define UART_SCR            7   /* Scratch Register */

/* Fatal multiplayer error codes */
#define MP_ERR_LOW_MEMORY       100
#define MP_ERR_NO_IPX           101
#define MP_ERR_SOCKET_FULL      102
#define MP_ERR_SOCKET_OPEN      103
#define MP_ERR_NO_COM_PORT      104

struct NetworkRing {
    unsigned short write_index;
    unsigned short read_index;
    unsigned char data[4096];
};

struct NetGameAdvertisement {
    char host[11], money[7];
    unsigned char track_count, tracks[9];
    int weapons;
};

struct SerialGameSettings {
    char money[7];
    unsigned char track_count, tracks[9], weapons;
};

extern struct NetGameAdvertisement network_game_ads[4];
void draw_network_game_list(int x, int y, int selected);

extern struct NetworkRing *incoming_rings[];
extern struct NetworkRing *outgoing_ring;
extern int network_peer;
extern unsigned char network_packet[19];
extern int network_packet_ready;

void flush_network_output(void);
void send_race_car_state(void);
void read_network_packet(void);
void receive_network_race_inputs(void);
void repeat_network_byte(unsigned char value);
int consume_network_marker(unsigned char value);
void send_network_byte(unsigned char value);
void poll_network_input(void);
void write_network_message(const unsigned char *data, int size, int kind);
int read_network_message(unsigned char *data, int kind);
void wait_bios_ticks(unsigned ticks);
int poll_network_sync(int mode, int players);
int poll_network_sync_ex(int mode, int players, void *data, int size);
extern unsigned char race_network_order[4];
void synchronize_race_peer_addresses(void);
extern int network_io_mode;
extern volatile struct NetworkRing *network_drain_ring;
void wait_network_drain(void);
void reset_network_buffers(void);
void clear_race_network_buffers(void);
int configure_network_players(int size, unsigned char **destinations);
int synchronize_race(int mode);
extern volatile int race_frame_ticks;
extern volatile int race_total_ticks;
extern volatile int next_network_send_tick;
extern int last_overlay_tick;
extern int network_peer_ids[10];
extern int network_local_id;
extern unsigned char network_peer_count;
extern unsigned char network_peer_blocks[5][1024];
extern unsigned char network_peer_flags[10];
extern struct NetworkRing *network_receive_ring;
extern struct NetworkRing *network_control_ring;
void reset_network_driver(void);
extern int network_transfer_size;
extern int network_player_map[10];
void sort_network_peers(int first, int last);
extern int lobby_peer_ids[4];
extern unsigned char lobby_peer_names[4][11];
void sort_lobby_peers(int first, int last);
extern char modem_response[];
extern char modem_reset_command[];
void reset_modem_response(void);
unsigned swap_network_word(unsigned value);
int probe_uart(unsigned port);
int detect_uart(unsigned port);
void shutdown_uart(unsigned port, unsigned irq);
extern unsigned network_serial_port, network_serial_baud;
extern int network_serial_irq;
void send_modem_command(const char *command);
int match_modem_response(char *text);
void update_uart_control(unsigned port);
extern unsigned uart_port_base;
extern int uart_transmit_fifo_size, uart_modem_status, uart_line_status;
void __interrupt uart_interrupt_handler(void);
int probe_modem_echo(unsigned port);
int probe_modem_ok(unsigned port);
void show_modem_connection_notice(void);
int reset_modem_with_dialog(void);
extern unsigned char network_mode_flags[4];
extern char network_init_label[];
extern char network_join_label[];
extern int network_menu_selection;
extern int network_menu_ready;
extern int network_connected;
extern int network_port_latch;
extern unsigned char ipx_local_address[10];
extern unsigned char ipx_peer_addresses[4][10];
int detect_ipx_driver(void);
void initialize_multiplayer_menu(void);
void toggle_network_connection(void);
void toggle_serial_connection(void);
void wait_serial_game(void);
void initialize_multiplayer_game(int money);
extern int network_profile_index, network_track_index;
int open_network_connection(void);
extern int network_join_ready;
extern int network_log_selection;
extern char serial_connection_label[];
extern char dial_modem_label[];
extern char answer_modem_label[];
extern unsigned char menu_multiplayer_enabled;
extern unsigned char menu_mp_init_enabled;
extern unsigned char menu_mp_join_enabled;
extern unsigned char menu_mp_modem_enabled;
void leave_multiplayer_menu(int announce);
void leave_network_game(void);
int initialize_network_driver(void);
void disable_network_timer(void);
extern volatile unsigned char tick_timer_active[3];
typedef void (*TickTimerHandler)(void);
extern TickTimerHandler volatile tick_timer_handlers[3];
void broadcast_network_tick(void);
void enable_network_timer(TickTimerHandler handler);
void enable_timer_1(TickTimerHandler handler);
void disable_timer_1(void);
void enable_timer_2(TickTimerHandler handler);
void disable_timer_2(void);
extern volatile unsigned short tick_timer_step;
extern volatile unsigned tick_count;
void set_tick_timer_step(unsigned short step);
void reset_network_message_counter(int value, int port);

void configure_multiplayer_game(int choice);
void choose_multiplayer_tracks(void);
int host_network_game(void);
int host_serial_game(void);

int wait_network_game(int x, int y, int game);

void dial_modem(void);

void configure_serial_port(int choice);

extern int multiplayer_track_offsets[9];

extern int multiplayer_menu_fade_active, multiplayer_menu_audio_active;
extern int multiplayer_results_pending, multiplayer_menu_idle;
void join_network_game(void);
void answer_modem(void);
void run_multiplayer_menu(int choice);

#endif

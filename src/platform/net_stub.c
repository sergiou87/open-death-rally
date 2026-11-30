#include "drally.h"
#include "network.h"

int network_transport_active = 0;
unsigned char serial_port_index = 0;
unsigned short serial_port_base = 0;
unsigned char serial_irq_line = 0;
unsigned char serial_rx_buffer[4096];
unsigned short serial_rx_head = 0;
unsigned short serial_rx_tail = 0;
unsigned char ipx_local_address[10];
unsigned char ipx_peer_addresses[4][10];

int detect_ipx_driver(void)
{
    return 0;
}

int initialize_network_transport(void)
{
    return 0;
}

void shutdown_network_transport(void)
{
    network_transport_active = 0;
}

int send_network_packet(const void *data, unsigned length)
{
    (void)data;
    (void)length;
    return 0;
}

int receive_network_packet(void *buffer, unsigned max_length)
{
    (void)buffer;
    (void)max_length;
    return 0;
}

int open_ipx_network(void)
{
    return 0;
}

void close_ipx_network(void)
{
}

int open_serial_network(void)
{
    return 0;
}

void close_serial_network(void)
{
}

int send_serial_bytes(const void *data, unsigned length)
{
    (void)data;
    (void)length;
    return 0;
}

int serial_bytes_available(void)
{
    return 0;
}

int read_serial_byte(void)
{
    return -1;
}

/* Multiplayer/serial stubs (IPX/Modem/Null-modem disabled in portable build) */
unsigned network_serial_port = 0;
unsigned network_serial_baud = 9600;
int network_serial_irq = 4;
char modem_initial_string[80] = "";
int selected_com_port = 0;

int configure_network_players(int size, unsigned char **destinations) { (void)size; (void)destinations; return 0; }
int detect_uart(unsigned port) { (void)port; return 0; }
int probe_serial_port(int port) { (void)port; return 0; }
void flush_network_output(void) {}
void initialize_multiplayer_game(int money) { (void)money; }
void initialize_multiplayer_menu(void) {}
int initialize_network_driver(void) { return 0; }
void leave_multiplayer_menu(int announce) { (void)announce; }
void poll_network_input(void) {}
int poll_network_sync(int mode, int players) { (void)mode; (void)players; return 0; }
int poll_network_sync_ex(int mode, int players, void *data, int size) { (void)mode; (void)players; (void)data; (void)size; return 0; }
void reset_network_buffers(void) {}
void reset_network_driver(void) {}
void reset_network_message_counter(int value, int port) { (void)value; (void)port; }
void send_network_byte(unsigned char b) { (void)b; }
void show_connection_error(int code) { (void)code; }
void run_multiplayer_menu(int choice) { (void)choice; }
void shutdown_multiplayer(void) {}
void wait_network_drain(void) {}

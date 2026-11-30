#include "drally.h"
#include "network.h"

int network_transport_active = 0;
unsigned char serial_port_index = 0;
unsigned short serial_port_base = 0;
unsigned char serial_irq_line = 0;
unsigned char serial_rx_buffer[4096];
unsigned short serial_rx_head = 0;
unsigned short serial_rx_tail = 0;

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

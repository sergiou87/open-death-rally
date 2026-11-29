#include "network.h"
#include <string.h>
#include "drally.h"
#include "ipx.h"
#include "ipxint.h"
#include "netdos.h"

extern unsigned network_sync_start;

#define PUT(value) \
    (outgoing_ring->data[outgoing_ring->write_index++ & 4095] = (value))

double gen_u8(void);
#pragma aux gen_u8 = "" parm nomemory [] value [8087] modify nomemory exact [8087];
void use_u8(double x);
#pragma aux use_u8 = "" parm nomemory [8087] modify nomemory exact [8087];
#define U8() use_u8(gen_u8())

void sort_network_peers(int first, int last)
{
    int left = first, right = last;
    int pivot = network_peer_ids[(first + last) / 2];
    int swap;

    do {
        while (network_peer_ids[left] < pivot)
            ++left;
        while (pivot < network_peer_ids[right])
            --right;
        if (left <= right) {
            swap = network_peer_ids[left];
            network_peer_ids[left] = network_peer_ids[right];
            network_peer_ids[right] = swap;
            swap = network_player_map[left];
            network_player_map[left] = network_player_map[right];
            network_player_map[right] = swap;
            for (swap = 0; swap < network_transfer_size; ++swap)
                network_peer_blocks[4][swap] = network_peer_blocks[left][swap];
            for (swap = 0; swap < network_transfer_size; ++swap)
                network_peer_blocks[left][swap] = network_peer_blocks[right][swap];
            for (swap = 0; swap < network_transfer_size; ++swap)
                network_peer_blocks[right][swap] = network_peer_blocks[4][swap];
            ++left;
            --right;
        }
    } while (left < right);
    if (first < right)
        sort_network_peers(first, right);
    if (left < last)
        sort_network_peers(left, last);
}

void wait_bios_ticks(unsigned ticks)
{
    unsigned deadline = *(volatile unsigned *)0x46c + ticks;

    while (deadline > *(volatile unsigned *)0x46c) {
    }
}

void start_bios_timeout(void)
{
    network_sync_start = *(volatile unsigned *)0x46c;
}

int bios_timeout_active(unsigned ticks)
{
    return *(volatile unsigned *)0x46c < network_sync_start + ticks;
}

void reset_network_buffers(void)
{
    int index;
    int peer;

    for (index = 0; index < 10; index++) {
        network_peer_ids[index] = 0;
    }
    network_peer_ids[0] = network_local_id;
    network_peer_count = 1;
    for (peer = 0; peer < 5; peer++) {
        for (index = 0; index < 1024; index++) {
            network_peer_blocks[peer][index] = 0;
        }
    }
    for (index = 0; index < 10; index++) {
        network_peer_flags[index] = 0;
    }
    memset(outgoing_ring->data, 0, sizeof(outgoing_ring->data));
    outgoing_ring->write_index = 0;
    outgoing_ring->read_index = 0;
    reset_network_driver();
    memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
    network_receive_ring->write_index = 0;
    network_receive_ring->read_index = 0;
    network_control_ring->write_index = 0;
    network_control_ring->read_index = 0;
}

int poll_network_sync(int mode, int players)
{
    return poll_network_sync_ex(mode, players, 0, 0);
}

int poll_network_sync_ex(int mode, int players, void *data, int size)
{
    unsigned done;
    int total;
    int status;
    int lowest;
    int index;
    int id;

    status = 0;
    total = size + 8;

    PUT(0xd3);
    PUT(mode);
    PUT(network_peer_count);
    PUT(network_local_id);
    PUT(network_local_id >> 8);
    PUT(network_local_id >> 16);
    PUT(network_local_id >> 24);
    for (index = 0; index < size; ++index)
        PUT(((unsigned char *)data)[index]);
    PUT(0xff);
    reset_network_driver();
    if (network_peer_count == players) {
        lowest = network_peer_ids[0];
        for (index = 1; index < network_peer_count; ++index)
            if (lowest > network_peer_ids[index])
                lowest = network_peer_ids[index];
        if (lowest == network_local_id) {
            lowest = 0;
            for (index = 0; index < network_peer_count; ++index)
                if (network_peer_ids[index] != network_local_id)
                    if (network_peer_flags[index] = network_peer_count)
                        ++lowest;
            if (lowest == network_peer_count - 1) {
                wait_bios_ticks(2);
                U8();
                PUT(0xc5);
                PUT(mode);
                PUT(network_peer_count);
                PUT(network_local_id);
                PUT(network_local_id >> 8);
                PUT(network_local_id >> 16);
                PUT(network_local_id >> 24);
                for (index = 0; index < size; ++index)
                    PUT(((unsigned char *)data)[index]);
                PUT(0xff);
                reset_network_driver();
                status = -1;
            }
        } else {
            while (network_receive_ring->write_index != network_receive_ring->read_index &&
                   status != -1) {
                if (network_receive_ring->data[(int)network_receive_ring->read_index & 4095] == 0xc5) {
                    start_bios_timeout();
                    done = 0;
                    while (network_receive_ring->data[
                               (network_receive_ring->read_index + size + 7) & 4095] != 0xff &&
                           !done) {
                        reset_network_driver();
                        if (!bios_timeout_active(5)) {
                            done = 1;
                            ++network_receive_ring->read_index;
                        }
                    }
                    if (done != 1) {
                        if (network_receive_ring->data[
                                (network_receive_ring->read_index + 1) & 4095] == mode) {
                            for (index = 0; index < total; ++index)
                                network_receive_ring->data[
                                    network_receive_ring->read_index++ & 4095] = 0;
                            status = -1;
                        } else {
                            network_receive_ring->read_index += total;
                        }
                    }
                } else {
                    ++network_receive_ring->read_index;
                }
            }
        }
    } else {
        while (network_receive_ring->write_index != network_receive_ring->read_index &&
               network_peer_count != players) {
            if (network_receive_ring->data[(int)network_receive_ring->read_index & 4095] == 0xd3) {
                start_bios_timeout();
                done = 0;
                while (network_receive_ring->data[
                           (network_receive_ring->read_index + size + 7) & 4095] != 0xff &&
                       !done) {
                    reset_network_driver();
                    if (!bios_timeout_active(5)) {
                        done = 1;
                        ++network_receive_ring->read_index;
                    }
                }
                if (done != 1) {
                    if (network_receive_ring->data[
                            (network_receive_ring->read_index + 1) & 4095] == mode) {
                        id = network_receive_ring->data[(network_receive_ring->read_index + 3) & 4095];
                        id += network_receive_ring->data[(network_receive_ring->read_index + 4) & 4095] << 8;
                        id += network_receive_ring->data[(network_receive_ring->read_index + 5) & 4095] << 16;
                        id += network_receive_ring->data[(network_receive_ring->read_index + 6) & 4095] << 24;
                        lowest = 0;
                        for (index = 0; index < 4; ++index)
                            if (id == network_peer_ids[index])
                                lowest = 1;
                        if (!lowest) {
                            if (lowest) {
                                index = network_peer_count;
                            }
                            network_peer_ids[network_peer_count] = id;
                            for (index = 0; index < size; ++index)
                                network_peer_blocks[network_peer_count][index] =
                                    network_receive_ring->data[
                                        (network_receive_ring->read_index + index + 7) & 4095];
                            ++network_peer_count;
                        }
                        for (index = 0; index < 4; ++index)
                            if (id == network_peer_ids[index]) {
                                network_peer_flags[index] = network_receive_ring->data[
                                    (network_receive_ring->read_index + 2) & 4095];
                                break;
                            }
                        for (index = 0; index < total; ++index)
                            network_receive_ring->data[
                                network_receive_ring->read_index++ & 4095] = 0;
                    } else {
                        network_receive_ring->read_index += total;
                    }
                }
            } else {
                ++network_receive_ring->read_index;
            }
        }
    }
    if (status == -1)
        return 255;
    U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8();
    return network_peer_count;
}

int configure_network_players(int size, unsigned char **destinations)
{
    int peer;
    int index;
    int own = 0;

    network_transfer_size = size;
    for (peer = 0; peer < 10; peer++) {
        network_player_map[peer] = peer;
    }
    sort_network_peers(0, network_peer_count - 1);
    for (peer = 0; peer < network_peer_count; ++peer) {
        if (network_peer_ids[peer] == network_local_id) {
            own = peer;
        }
        if (network_peer_ids[peer] != network_local_id) {
            for (index = 0; index < size; ++index) {
                destinations[peer][index] = network_peer_blocks[peer][index];
            }
        }
    }
    network_receive_ring->write_index = 0;
    network_receive_ring->read_index = 0;
    network_control_ring->write_index = 0;
    network_control_ring->read_index = 0;
    return own;
}

void wait_network_drain(void)
{
    while (network_io_mode != 2
           && network_drain_ring->read_index != network_drain_ring->write_index) {
    }
    if (network_io_mode != 2) {
        unsigned deadline = *(volatile unsigned *)0x46c + 2;
        while (deadline > *(volatile unsigned *)0x46c) {
        }
    }
}

int ipx_packet_from_local(int packet)
{
    const struct IpxPacketHeader __far *header = ipx_packets[packet];
    const unsigned char *local = ipx_local_address;
    return ( (local)[0] == (header)->source.network_node[0] && (local)[1] == (header)->source.network_node[1] && (local)[2] == (header)->source.network_node[2] && (local)[3] == (header)->source.network_node[3] && (local)[4] == (header)->source.network_node[4] && (local)[5] == (header)->source.network_node[5] && (local)[6] == (header)->source.network_node[6] && (local)[7] == (header)->source.network_node[7] && (local)[8] == (header)->source.network_node[8] && (local)[9] == (header)->source.network_node[9]);
}

int ipx_find_source_peer(int packet)
{
    int peer;
    int matched;
    for (peer = 0; peer < 4; ++peer) {
        const struct IpxPacketHeader __far *header = ipx_packets[packet];
        if (( (ipx_peer_addresses[peer])[0] == (header)->source.network_node[0] && (ipx_peer_addresses[peer])[1] == (header)->source.network_node[1] && (ipx_peer_addresses[peer])[2] == (header)->source.network_node[2] && (ipx_peer_addresses[peer])[3] == (header)->source.network_node[3] && (ipx_peer_addresses[peer])[4] == (header)->source.network_node[4] && (ipx_peer_addresses[peer])[5] == (header)->source.network_node[5] && (ipx_peer_addresses[peer])[6] == (header)->source.network_node[6] && (ipx_peer_addresses[peer])[7] == (header)->source.network_node[7] && (ipx_peer_addresses[peer])[8] == (header)->source.network_node[8] && (ipx_peer_addresses[peer])[9] == (header)->source.network_node[9]))
            matched = peer;
    }
    return matched;
}

void send_network_byte(unsigned char value)
{
    if (network_io_mode == 2) {
        ipx_send_event->fragments[1].size = 1;
        *ipx_send_payload = value;
        memset(&ipx_send_frame, 0, sizeof(ipx_send_frame));
        ipx_send_frame.es = (FP_OFF(ipx_send_event) >> 4) & 0xffff;
        ipx_send_frame.ebx = 3;
        SIMULATE_IPX(&ipx_send_frame);
        if (ipx_send_frame.eax)
            multiplayer_error = 0xca;
    }
    if (network_io_mode == 1 || network_io_mode == 3 || network_io_mode == 4) {
        volatile struct NetworkRing *ring = network_drain_ring;
        unsigned port;
        ring->data[ring->write_index & 4095] = value;
        port = network_serial_port;
        ++ring->write_index;
        update_uart_control(port);
    }
}

void poll_network_input(void)
{
    int packet, byte, peer;

    if (network_io_mode == 2) {
        memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
        ipx_call_frame.ebx = 0x0a;
        simulate_ipx_interrupt();
        for (packet = 15; packet >= 0; --packet) {
            const struct IpxEventControlBlock __far *event = ipx_event_blocks[packet];

            if (event->in_use == 0 && event->completion == 0) {
                if (!ipx_packet_from_local(packet)) {
                    peer = ipx_find_source_peer(packet);
                    for (byte = 0; byte < (int)swap_network_word(ipx_packets[packet]->length) - 30;
                         ++byte) {
                        incoming_rings[peer]->data[incoming_rings[peer]->write_index & 4095] =
                            ipx_payloads[packet][byte];
                        ++incoming_rings[peer]->write_index;
                    }
                }
                ipx_event_blocks[packet]->in_use = 0xfe;
                listen_ipx_event(packet);
            }
        }
    }
    if (network_io_mode == 1 || network_io_mode == 3 || network_io_mode == 4) {
        for (;;) {
            struct NetworkRing *received = network_control_ring;

            if (received->write_index == received->read_index)
                break;
            incoming_rings[0]->data[incoming_rings[0]->write_index & 4095] =
                received->data[received->read_index & 4095];
            ++incoming_rings[0]->write_index;
            ++received->read_index;
        }
    }
}

void reset_network_driver(void)
{
    int packet, byte, serial_count, packet_bytes;

    if (network_io_mode == 1 || network_io_mode == 3 || network_io_mode == 4) {
        for (;;) {
            struct NetworkRing *control = network_control_ring;

            if (control->write_index == control->read_index)
                break;
            network_receive_ring->data[network_receive_ring->write_index & 4095] =
                control->data[control->read_index & 4095];
            ++network_receive_ring->write_index;
            ++control->read_index;
        }
    }
    if (network_io_mode == 2) {
        for (packet = 15; packet >= 0; --packet) {
            const struct IpxEventControlBlock __far *event = ipx_event_blocks[packet];

            if (event->in_use == 0 && event->completion == 0) {
                if (!ipx_packet_from_local(packet)) {
                    for (byte = 0; byte < (int)swap_network_word(ipx_packets[packet]->length) - 30; ++byte) {
                        const unsigned char __far *payload = ipx_payloads[packet];
                        network_receive_ring->data[network_receive_ring->write_index & 4095] =
                            payload[byte];
                        ++network_receive_ring->write_index;
                    }
                }
                ipx_event_blocks[packet]->in_use = 0xfe;
                listen_ipx_event(packet);
            }
        }
    }
    serial_count = 0;
    packet_bytes = 0;
    while (outgoing_ring->write_index != outgoing_ring->read_index) {
        if (network_io_mode == 1 || network_io_mode == 3 || network_io_mode == 4) {
            network_drain_ring->data[network_drain_ring->write_index & 4095] =
                outgoing_ring->data[outgoing_ring->read_index & 4095];
            ++network_drain_ring->write_index;
            if (++serial_count >= 1000) {
                update_uart_control(network_serial_port);
                serial_count = 0;
            }
        }
        if (network_io_mode == 2) {
            ipx_send_payload[packet_bytes] = outgoing_ring->data[outgoing_ring->read_index & 4095];
            if (++packet_bytes >= ipx_payload_limit) {
                ipx_send_event->fragments[1].size = packet_bytes;
                send_ipx_packet();
            }
        }
        ++outgoing_ring->read_index;
    }
    if (packet_bytes > 0) {
        ipx_send_event->fragments[1].size = packet_bytes;
        send_ipx_packet();
    }
    if (serial_count > 0)
        update_uart_control(network_serial_port);
    if (network_io_mode == 2) {
        memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
        ipx_call_frame.ebx = 10;
        simulate_ipx_interrupt();
    }
}

void flush_network_output(void)
{
    int serial_count = 0;
    int packet_count = 0;

    while (outgoing_ring->write_index != outgoing_ring->read_index) {
        if (network_io_mode == 1 || network_io_mode == 3 || network_io_mode == 4) {
            network_drain_ring->data[network_drain_ring->write_index & 4095] =
                outgoing_ring->data[outgoing_ring->read_index & 4095];
            ++network_drain_ring->write_index;
            if (++serial_count >= 1000) {
                update_uart_control(network_serial_port);
                serial_count = 0;
            }
        }
        if (network_io_mode == 2) {
            ipx_send_payload[packet_count] =
                outgoing_ring->data[outgoing_ring->read_index & 4095];
            ++packet_count;
            if (packet_count >= ipx_payload_limit) {
                ipx_send_event->fragments[1].size = packet_count;
                send_ipx_packet();
            }
        }
        ++outgoing_ring->read_index;
    }
    if (packet_count > 0) {
        ipx_send_event->fragments[1].size = packet_count;
        send_ipx_packet();
    }
    if (serial_count > 0)
        update_uart_control(network_serial_port);
    if (network_io_mode == 2) {
        memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
        ipx_call_frame.ebx = 10;
        simulate_ipx_interrupt();
    }
}

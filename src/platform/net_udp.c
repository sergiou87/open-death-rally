#include "drally.h"
#include "network.h"
#include "platform.h"
#include "net_udp.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <process.h>
typedef SOCKET net_socket_t;
#define NET_INVALID_SOCKET INVALID_SOCKET
#define net_close_socket closesocket
#define net_getpid _getpid
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
typedef int net_socket_t;
#define NET_INVALID_SOCKET (-1)
#define net_close_socket close
#define net_getpid getpid
#endif

#define DR_UDP_MAGIC0 'D'
#define DR_UDP_MAGIC1 'R'
#define DR_UDP_MAGIC2 'U'
#define DR_UDP_MAGIC3 '1'

#define DR_UDP_HDR_SIZE 16
#define DR_UDP_MAX_PAYLOAD 1384
#define DR_UDP_MAX_PACKET (DR_UDP_HDR_SIZE + DR_UDP_MAX_PAYLOAD)

#define DR_UDP_PKT_DATA 0
#define DR_UDP_PKT_HELLO 1

#define DR_UDP_MAX_PEERS 12
#define DR_UDP_PEER_TIMEOUT_MS 15000ULL
#define DR_UDP_HELLO_INTERVAL_MS 250ULL
#define DR_UDP_INUSE_INTERVAL_MS 250ULL

struct UdpPeer {
    int active;
    struct sockaddr_in addr;
    unsigned char sender_id[10];
    uint64_t last_seen_ms;
};

/* Global variables expected by the rest of the game */
int network_transport_active = 0;
unsigned char serial_port_index = 0;
unsigned short serial_port_base = 0;
unsigned char serial_irq_line = 0;
unsigned char serial_rx_buffer[4096];
unsigned short serial_rx_head = 0;
unsigned short serial_rx_tail = 0;
unsigned char ipx_local_address[10];
unsigned char ipx_peer_addresses[4][10];

unsigned network_serial_port = 0;
unsigned network_serial_baud = 9600;
int network_serial_irq = 4;
char modem_initial_string[80] = "";
int selected_com_port = 0;

struct NetworkRing *network_control_ring = NULL;
int network_peer_ids[10];
unsigned char network_peer_blocks[5][1024];
unsigned char network_peer_flags[10];
int network_player_map[10];
int network_transfer_size = 0;

/* Ring buffer storage */
static struct NetworkRing g_outgoing_ring_storage;
static struct NetworkRing g_receive_ring_storage;
static struct NetworkRing g_control_ring_storage;
static struct NetworkRing g_incoming_rings_storage[4];

/* UDP transport state */
static net_socket_t g_sock = NET_INVALID_SOCKET;
static int g_udp_mode = NET_UDP_MODE_NONE;
static unsigned short g_udp_port = DR_UDP_DEFAULT_PORT;
static struct sockaddr_in g_direct_host_addr;
static int g_has_direct_host = 0;
static struct UdpPeer g_peers[DR_UDP_MAX_PEERS];
static int g_identity_ready = 0;
static uint64_t g_last_hello_ms = 0;
static uint64_t g_last_inuse_ms = 0;
static char g_last_host_spec[64] = "127.0.0.1";

#ifdef _WIN32
static int g_wsa_initialized = 0;
#endif

static void ensure_rings_initialized(void)
{
    int i;
    if (!outgoing_ring)
        outgoing_ring = &g_outgoing_ring_storage;
    if (!network_receive_ring)
        network_receive_ring = &g_receive_ring_storage;
    if (!network_control_ring)
        network_control_ring = &g_control_ring_storage;
    for (i = 0; i < 4; ++i) {
        if (!incoming_rings[i])
            incoming_rings[i] = &g_incoming_rings_storage[i];
    }
}

static void clear_all_rings(void)
{
    int i;
    ensure_rings_initialized();
    outgoing_ring->write_index = 0;
    outgoing_ring->read_index = 0;
    network_receive_ring->write_index = 0;
    network_receive_ring->read_index = 0;
    network_control_ring->write_index = 0;
    network_control_ring->read_index = 0;
    for (i = 0; i < 4; ++i) {
        incoming_rings[i]->write_index = 0;
        incoming_rings[i]->read_index = 0;
    }
}

static void ensure_identity(void)
{
    uint64_t seed;
    uint32_t id_lo, id_hi;

    if (g_identity_ready)
        return;

    seed = SDL_GetPerformanceCounter();
    seed ^= ((uint64_t)(unsigned)net_getpid() << 24);
    seed ^= ((uint64_t)(uintptr_t)&g_sock >> 3);
    srand((unsigned)(seed ^ (seed >> 32)));

    id_lo = (uint32_t)(seed ^ (uint32_t)rand());
    id_hi = (uint32_t)((seed >> 32) ^ ((uint32_t)rand() << 16) ^ (uint32_t)net_getpid());
    if ((id_lo & 0x7fffffffU) == 0)
        id_lo = 1;

    /* Positive 32-bit ID so sort_network_peers signed int comparison is clean */
    network_local_id = (int)(id_lo & 0x7fffffffU);

    ipx_local_address[0] = 'D';
    ipx_local_address[1] = 'R';
    ipx_local_address[2] = (unsigned char)(id_lo & 0xff);
    ipx_local_address[3] = (unsigned char)((id_lo >> 8) & 0xff);
    ipx_local_address[4] = (unsigned char)((id_lo >> 16) & 0xff);
    ipx_local_address[5] = (unsigned char)((id_lo >> 24) & 0xff);
    ipx_local_address[6] = (unsigned char)(id_hi & 0xff);
    ipx_local_address[7] = (unsigned char)((id_hi >> 8) & 0xff);
    ipx_local_address[8] = (unsigned char)((id_hi >> 16) & 0xff);
    ipx_local_address[9] = (unsigned char)((id_hi >> 24) & 0xff);

    g_identity_ready = 1;
}

static int socket_set_nonblocking(net_socket_t s)
{
#ifdef _WIN32
    u_long mode = 1;
    return ioctlsocket(s, FIONBIO, &mode) == 0;
#else
    int flags = fcntl(s, F_GETFL, 0);
    if (flags < 0)
        return 0;
    return fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}

static int net_platform_init(void)
{
#ifdef _WIN32
    if (!g_wsa_initialized) {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
            return 0;
        g_wsa_initialized = 1;
    }
#endif
    return 1;
}

static int addr_equal(const struct sockaddr_in *a, const struct sockaddr_in *b)
{
    return a->sin_addr.s_addr == b->sin_addr.s_addr && a->sin_port == b->sin_port;
}

static void prune_stale_peers(uint64_t now_ms)
{
    int i;
    for (i = 0; i < DR_UDP_MAX_PEERS; ++i) {
        if (!g_peers[i].active)
            continue;
        /* Keep configured direct host entry alive even if temporarily quiet */
        if (g_udp_mode == NET_UDP_MODE_DIRECT_CLIENT && g_has_direct_host &&
            addr_equal(&g_peers[i].addr, &g_direct_host_addr)) {
            continue;
        }
        if (now_ms > g_peers[i].last_seen_ms + DR_UDP_PEER_TIMEOUT_MS) {
            g_peers[i].active = 0;
        }
    }
}

static void record_peer(const struct sockaddr_in *addr, const unsigned char sender_id[10], uint64_t now_ms)
{
    int i;
    int empty_slot = -1;
    int oldest_slot = 0;
    uint64_t oldest_ms = UINT64_MAX;

    for (i = 0; i < DR_UDP_MAX_PEERS; ++i) {
        if (g_peers[i].active) {
            if (addr_equal(&g_peers[i].addr, addr) ||
                (sender_id && memcmp(g_peers[i].sender_id, sender_id, 10) == 0)) {
                g_peers[i].addr = *addr;
                if (sender_id)
                    memcpy(g_peers[i].sender_id, sender_id, 10);
                g_peers[i].last_seen_ms = now_ms;
                return;
            }
            if (g_peers[i].last_seen_ms < oldest_ms) {
                oldest_ms = g_peers[i].last_seen_ms;
                oldest_slot = i;
            }
        } else if (empty_slot < 0) {
            empty_slot = i;
        }
    }

    if (empty_slot < 0)
        empty_slot = oldest_slot;

    g_peers[empty_slot].active = 1;
    g_peers[empty_slot].addr = *addr;
    if (sender_id)
        memcpy(g_peers[empty_slot].sender_id, sender_id, 10);
    else
        memset(g_peers[empty_slot].sender_id, 0, 10);
    g_peers[empty_slot].last_seen_ms = now_ms;
}

static void send_raw_udp(const unsigned char *buf, int len, const struct sockaddr_in *dst)
{
    if (g_sock == NET_INVALID_SOCKET || !dst || len <= 0)
        return;
    (void)sendto(g_sock, (const char *)buf, len, 0,
                 (const struct sockaddr *)dst, sizeof(*dst));
}

static void send_hello_packets(uint64_t now_ms)
{
    unsigned char pkt[DR_UDP_HDR_SIZE];
    struct sockaddr_in dst;

    if (g_sock == NET_INVALID_SOCKET)
        return;
    if (g_udp_mode != NET_UDP_MODE_LAN_CLIENT && g_udp_mode != NET_UDP_MODE_DIRECT_CLIENT)
        return;
    if (g_last_hello_ms != 0 && now_ms < g_last_hello_ms + DR_UDP_HELLO_INTERVAL_MS)
        return;

    g_last_hello_ms = now_ms;
    pkt[0] = DR_UDP_MAGIC0;
    pkt[1] = DR_UDP_MAGIC1;
    pkt[2] = DR_UDP_MAGIC2;
    pkt[3] = DR_UDP_MAGIC3;
    pkt[4] = (unsigned char)network_port_latch;
    pkt[5] = DR_UDP_PKT_HELLO;
    memcpy(pkt + 6, ipx_local_address, 10);

    if (g_udp_mode == NET_UDP_MODE_DIRECT_CLIENT && g_has_direct_host) {
        send_raw_udp(pkt, DR_UDP_HDR_SIZE, &g_direct_host_addr);
    } else if (g_udp_mode == NET_UDP_MODE_LAN_CLIENT) {
        /* Broadcast on LAN */
        memset(&dst, 0, sizeof(dst));
        dst.sin_family = AF_INET;
        dst.sin_port = htons(g_udp_port);
        dst.sin_addr.s_addr = htonl(INADDR_BROADCAST);
        send_raw_udp(pkt, DR_UDP_HDR_SIZE, &dst);

        /* Also probe loopback so two local instances discover each other on LAN */
        dst.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        send_raw_udp(pkt, DR_UDP_HDR_SIZE, &dst);
    }
}

static void send_udp_payload(unsigned char channel, const unsigned char *payload, int payload_len)
{
    unsigned char pkt[DR_UDP_MAX_PACKET];
    int total_len;
    int i;

    if (g_sock == NET_INVALID_SOCKET || payload_len <= 0)
        return;
    if (payload_len > DR_UDP_MAX_PAYLOAD)
        payload_len = DR_UDP_MAX_PAYLOAD;

    ensure_identity();

    pkt[0] = DR_UDP_MAGIC0;
    pkt[1] = DR_UDP_MAGIC1;
    pkt[2] = DR_UDP_MAGIC2;
    pkt[3] = DR_UDP_MAGIC3;
    pkt[4] = channel;
    pkt[5] = DR_UDP_PKT_DATA;
    memcpy(pkt + 6, ipx_local_address, 10);
    memcpy(pkt + DR_UDP_HDR_SIZE, payload, (size_t)payload_len);
    total_len = DR_UDP_HDR_SIZE + payload_len;

    if (g_udp_mode == NET_UDP_MODE_DIRECT_CLIENT && g_has_direct_host) {
        send_raw_udp(pkt, total_len, &g_direct_host_addr);
        return;
    }

    for (i = 0; i < DR_UDP_MAX_PEERS; ++i) {
        if (g_peers[i].active) {
            send_raw_udp(pkt, total_len, &g_peers[i].addr);
        }
    }

    /* In host/LAN lobby mode, also broadcast lobby messages so new LAN clients see them */
    if (channel == 0 && (g_udp_mode == NET_UDP_MODE_HOST || g_udp_mode == NET_UDP_MODE_LAN_CLIENT)) {
        struct sockaddr_in bcast;
        memset(&bcast, 0, sizeof(bcast));
        bcast.sin_family = AF_INET;
        bcast.sin_port = htons(g_udp_port);
        bcast.sin_addr.s_addr = htonl(INADDR_BROADCAST);
        send_raw_udp(pkt, total_len, &bcast);
    }
}

static void push_bytes_to_ring(struct NetworkRing *ring, const unsigned char *data, int len)
{
    int i;
    if (!ring || !data || len <= 0)
        return;
    for (i = 0; i < len; ++i) {
        ring->data[ring->write_index & 4095] = data[i];
        ring->write_index = (unsigned short)((ring->write_index + 1) & 4095);
    }
}

static void relay_to_other_peers(const unsigned char *pkt, int total_len,
                                 const struct sockaddr_in *from_addr,
                                 const unsigned char sender_id[10])
{
    int i;
    if (g_udp_mode != NET_UDP_MODE_HOST)
        return;
    for (i = 0; i < DR_UDP_MAX_PEERS; ++i) {
        if (!g_peers[i].active)
            continue;
        if (addr_equal(&g_peers[i].addr, from_addr))
            continue;
        if (memcmp(g_peers[i].sender_id, sender_id, 10) == 0)
            continue;
        send_raw_udp(pkt, total_len, &g_peers[i].addr);
    }
}

static void pump_udp_incoming(int route_to_peer_rings)
{
    unsigned char pkt[DR_UDP_MAX_PACKET];
    struct sockaddr_in from;
    uint64_t now_ms;
    int budget = 64;

    if (g_sock == NET_INVALID_SOCKET)
        return;

    ensure_rings_initialized();
    ensure_identity();
    now_ms = SDL_GetTicks64();
    prune_stale_peers(now_ms);
    send_hello_packets(now_ms);

    while (budget-- > 0) {
#ifdef _WIN32
        int from_len = sizeof(from);
        int n = recvfrom(g_sock, (char *)pkt, sizeof(pkt), 0,
                         (struct sockaddr *)&from, &from_len);
#else
        socklen_t from_len = sizeof(from);
        ssize_t n = recvfrom(g_sock, pkt, sizeof(pkt), 0,
                             (struct sockaddr *)&from, &from_len);
#endif
        if (n <= 0)
            break;
        if (n < DR_UDP_HDR_SIZE)
            continue;
        if (pkt[0] != DR_UDP_MAGIC0 || pkt[1] != DR_UDP_MAGIC1 ||
            pkt[2] != DR_UDP_MAGIC2 || pkt[3] != DR_UDP_MAGIC3) {
            continue;
        }

        /* Ignore our own echoed/broadcast packets */
        if (memcmp(pkt + 6, ipx_local_address, 10) == 0)
            continue;

        record_peer(&from, pkt + 6, now_ms);

        if (pkt[5] == DR_UDP_PKT_HELLO) {
            /* If host receives a HELLO, reply with a HELLO so client immediately knows host address */
            if (g_udp_mode == NET_UDP_MODE_HOST) {
                unsigned char reply[DR_UDP_HDR_SIZE];
                reply[0] = DR_UDP_MAGIC0;
                reply[1] = DR_UDP_MAGIC1;
                reply[2] = DR_UDP_MAGIC2;
                reply[3] = DR_UDP_MAGIC3;
                reply[4] = (unsigned char)network_port_latch;
                reply[5] = DR_UDP_PKT_HELLO;
                memcpy(reply + 6, ipx_local_address, 10);
                send_raw_udp(reply, DR_UDP_HDR_SIZE, &from);
            }
            continue;
        }

        if (pkt[5] != DR_UDP_PKT_DATA)
            continue;

        /* Host relays client packets to all other connected clients (star topology) */
        relay_to_other_peers(pkt, (int)n, &from, pkt + 6);

        /* Deliver to local rings if packet matches our active channel */
        if (pkt[4] == (unsigned char)network_port_latch) {
            int payload_len = (int)n - DR_UDP_HDR_SIZE;
            const unsigned char *payload = pkt + DR_UDP_HDR_SIZE;

            if (route_to_peer_rings) {
                int peer;
                int matched = 0;
                for (peer = 0; peer < 4; ++peer) {
                    if (memcmp(ipx_peer_addresses[peer], pkt + 6, 10) == 0) {
                        push_bytes_to_ring(incoming_rings[peer], payload, payload_len);
                        matched = 1;
                        break;
                    }
                }
                if (!matched) {
                    push_bytes_to_ring(network_receive_ring, payload, payload_len);
                }
            } else {
                push_bytes_to_ring(network_receive_ring, payload, payload_len);
            }
        }
    }
}

static void flush_outgoing_ring_now(void)
{
    unsigned char chunk[DR_UDP_MAX_PAYLOAD];
    int count = 0;

    ensure_rings_initialized();
    if (g_sock == NET_INVALID_SOCKET) {
        outgoing_ring->read_index = outgoing_ring->write_index;
        return;
    }

    while (outgoing_ring->read_index != outgoing_ring->write_index) {
        chunk[count++] = outgoing_ring->data[outgoing_ring->read_index & 4095];
        outgoing_ring->read_index = (unsigned short)((outgoing_ring->read_index + 1) & 4095);
        if (count == DR_UDP_MAX_PAYLOAD) {
            send_udp_payload((unsigned char)network_port_latch, chunk, count);
            count = 0;
        }
    }
    if (count > 0) {
        send_udp_payload((unsigned char)network_port_latch, chunk, count);
    }
}

/* Public UDP lifecycle API */

static int open_udp_socket(int bind_fixed_port, unsigned short port)
{
    struct sockaddr_in bind_addr;
    int opt = 1;

    net_udp_close();
    if (!net_platform_init())
        return 0;

    ensure_rings_initialized();
    ensure_identity();

    g_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (g_sock == NET_INVALID_SOCKET)
        return 0;

    (void)setsockopt(g_sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));
    (void)setsockopt(g_sock, SOL_SOCKET, SO_BROADCAST, (const char *)&opt, sizeof(opt));

    memset(&bind_addr, 0, sizeof(bind_addr));
    bind_addr.sin_family = AF_INET;
    bind_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    bind_addr.sin_port = bind_fixed_port ? htons(port) : 0;

    if (bind(g_sock, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) != 0) {
        net_close_socket(g_sock);
        g_sock = NET_INVALID_SOCKET;
        return 0;
    }

    if (!socket_set_nonblocking(g_sock)) {
        net_close_socket(g_sock);
        g_sock = NET_INVALID_SOCKET;
        return 0;
    }

    g_udp_port = port;
    g_last_hello_ms = 0;
    g_last_inuse_ms = 0;
    memset(g_peers, 0, sizeof(g_peers));
    network_transport_active = 1;
    clear_all_rings();
    return 1;
}

int net_udp_start_host(unsigned short port)
{
    if (port == 0)
        port = DR_UDP_DEFAULT_PORT;
    if (!open_udp_socket(1, port))
        return 0;
    g_udp_mode = NET_UDP_MODE_HOST;
    g_has_direct_host = 0;
    return 1;
}

int net_udp_start_lan_client(unsigned short port)
{
    if (port == 0)
        port = DR_UDP_DEFAULT_PORT;
    if (!open_udp_socket(0, port))
        return 0;
    g_udp_mode = NET_UDP_MODE_LAN_CLIENT;
    g_has_direct_host = 0;
    send_hello_packets(SDL_GetTicks64());
    return 1;
}

int net_udp_start_direct_client(const char *host_spec)
{
    char host_buf[128];
    char port_buf[16];
    const char *colon;
    unsigned short port = DR_UDP_DEFAULT_PORT;
    struct addrinfo hints, *res = NULL;
    struct sockaddr_in target;

    if (!host_spec || !host_spec[0])
        return 0;

    strncpy(g_last_host_spec, host_spec, sizeof(g_last_host_spec) - 1);
    g_last_host_spec[sizeof(g_last_host_spec) - 1] = '\0';

    colon = strrchr(host_spec, ':');
    if (colon && colon != host_spec) {
        size_t host_len = (size_t)(colon - host_spec);
        int parsed_port;
        if (host_len >= sizeof(host_buf))
            host_len = sizeof(host_buf) - 1;
        memcpy(host_buf, host_spec, host_len);
        host_buf[host_len] = '\0';
        parsed_port = atoi(colon + 1);
        if (parsed_port <= 0 || parsed_port > 65535)
            return 0;
        port = (unsigned short)parsed_port;
    } else {
        strncpy(host_buf, host_spec, sizeof(host_buf) - 1);
        host_buf[sizeof(host_buf) - 1] = '\0';
    }

    if (!net_platform_init())
        return 0;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    snprintf(port_buf, sizeof(port_buf), "%u", (unsigned)port);

    if (getaddrinfo(host_buf, port_buf, &hints, &res) != 0 || !res)
        return 0;

    memcpy(&target, res->ai_addr, sizeof(target));
    freeaddrinfo(res);

    if (!open_udp_socket(0, port))
        return 0;

    g_udp_mode = NET_UDP_MODE_DIRECT_CLIENT;
    g_direct_host_addr = target;
    g_has_direct_host = 1;
    record_peer(&g_direct_host_addr, NULL, SDL_GetTicks64());
    send_hello_packets(SDL_GetTicks64());
    return 1;
}

void net_udp_close(void)
{
    disable_network_timer();
    if (g_sock != NET_INVALID_SOCKET) {
        net_close_socket(g_sock);
        g_sock = NET_INVALID_SOCKET;
    }
    g_udp_mode = NET_UDP_MODE_NONE;
    g_has_direct_host = 0;
    memset(g_peers, 0, sizeof(g_peers));
    network_transport_active = 0;
    clear_all_rings();
}

int net_udp_get_mode(void)
{
    return g_udp_mode;
}

unsigned short net_udp_get_port(void)
{
    return g_udp_port;
}

const char *net_udp_get_last_host(void)
{
    return g_last_host_spec;
}

/* Engine network interface */

int detect_ipx_driver(void)
{
    return 1;
}

int initialize_network_transport(void)
{
    ensure_rings_initialized();
    ensure_identity();
    return g_sock != NET_INVALID_SOCKET;
}

void shutdown_network_transport(void)
{
    net_udp_close();
}

int initialize_network_driver(void)
{
    ensure_rings_initialized();
    ensure_identity();
    if (g_sock == NET_INVALID_SOCKET) {
        if (!net_udp_start_lan_client(DR_UDP_DEFAULT_PORT))
            return 0;
    }
    clear_all_rings();
    network_transport_active = 1;
    return 1;
}

void shutdown_multiplayer(void)
{
    /*
     * Note: nethost.c calls shutdown_multiplayer() + initialize_network_driver()
     * when switching network_port_latch from lobby (0) to game room (1..4).
     * Keep the UDP socket & peer table open across channel switches; full teardown
     * happens in net_udp_close() (called by leave_multiplayer_menu / app exit).
     */
    disable_network_timer();
    clear_all_rings();
}

void reset_network_driver(void)
{
    if (g_sock == NET_INVALID_SOCKET)
        return;
    flush_outgoing_ring_now();
    pump_udp_incoming(0);
}

void flush_network_output(void)
{
    if (g_sock == NET_INVALID_SOCKET)
        return;
    flush_outgoing_ring_now();
}

void poll_network_input(void)
{
    if (g_sock == NET_INVALID_SOCKET)
        return;
    pump_udp_incoming(1);
}

void send_network_byte(unsigned char b)
{
    if (g_sock == NET_INVALID_SOCKET)
        return;
    send_udp_payload((unsigned char)network_port_latch, &b, 1);
}

void reset_network_message_counter(int value, int port)
{
    unsigned char frame[9];
    uint64_t now_ms;

    if (g_sock == NET_INVALID_SOCKET || port <= 0)
        return;

    now_ms = SDL_GetTicks64();
    if (g_last_inuse_ms != 0 && now_ms < g_last_inuse_ms + DR_UDP_INUSE_INTERVAL_MS)
        return;
    g_last_inuse_ms = now_ms;

    /* Framed kind=18 message on lobby channel 0: [port-1, value] */
    frame[0] = 0xfe;
    frame[1] = 18;
    frame[2] = 0;
    frame[3] = 2;
    frame[4] = (unsigned char)(port - 1);
    frame[5] = (unsigned char)value;
    frame[6] = 0xff;
    send_udp_payload(0, frame, 7);
}

void wait_network_drain(void)
{
    flush_network_output();
    platform_delay_ms(50);
}

void reset_network_buffers(void)
{
    int index;

    ensure_rings_initialized();
    ensure_identity();

    for (index = 0; index < 10; ++index) {
        network_peer_ids[index] = 0;
        network_peer_flags[index] = 0;
    }
    network_peer_count = 0;
    network_receive_ring->write_index = 0;
    network_receive_ring->read_index = 0;
    outgoing_ring->write_index = 0;
    outgoing_ring->read_index = 0;
}

void sort_network_peers(int first, int last)
{
    int left, right, pivot, value;

    left = first;
    right = last;
    pivot = network_peer_ids[(first + last) >> 1];
    do {
        while (network_peer_ids[left] < pivot)
            ++left;
        while (pivot < network_peer_ids[right])
            --right;
        if (left <= right) {
            value = network_peer_ids[left];
            network_peer_ids[left] = network_peer_ids[right];
            network_peer_ids[right] = value;
            ++left;
            --right;
        }
    } while (left <= right);
    if (first < right)
        sort_network_peers(first, right);
    if (left < last)
        sort_network_peers(left, last);
}

int poll_network_sync_ex(int mode, int players, void *data, int size)
{
    int index, peer_id, done;
    int offset;
    unsigned char peer_count_byte;
    unsigned char byte;

    ensure_rings_initialized();
    ensure_identity();

    network_transfer_size = size;
    if (network_peer_count == 0) {
        network_peer_ids[0] = network_local_id;
        network_peer_count = 1;
        if (size > 0 && data) {
            memcpy(network_peer_blocks[0], data, (size_t)size);
        }
    }

    outgoing_ring->data[outgoing_ring->write_index & 4095] = 0xd3;
    outgoing_ring->write_index = (unsigned short)((outgoing_ring->write_index + 1) & 4095);
    outgoing_ring->data[outgoing_ring->write_index & 4095] = (unsigned char)mode;
    outgoing_ring->write_index = (unsigned short)((outgoing_ring->write_index + 1) & 4095);
    outgoing_ring->data[outgoing_ring->write_index & 4095] = (unsigned char)network_local_id;
    outgoing_ring->write_index = (unsigned short)((outgoing_ring->write_index + 1) & 4095);
    outgoing_ring->data[outgoing_ring->write_index & 4095] = (unsigned char)(network_local_id >> 8);
    outgoing_ring->write_index = (unsigned short)((outgoing_ring->write_index + 1) & 4095);
    outgoing_ring->data[outgoing_ring->write_index & 4095] = (unsigned char)(network_local_id >> 16);
    outgoing_ring->write_index = (unsigned short)((outgoing_ring->write_index + 1) & 4095);
    outgoing_ring->data[outgoing_ring->write_index & 4095] = (unsigned char)(network_local_id >> 24);
    outgoing_ring->write_index = (unsigned short)((outgoing_ring->write_index + 1) & 4095);
    outgoing_ring->data[outgoing_ring->write_index & 4095] = network_peer_count;
    outgoing_ring->write_index = (unsigned short)((outgoing_ring->write_index + 1) & 4095);
    if (size > 0 && data) {
        for (offset = 0; offset < size; ++offset) {
            outgoing_ring->data[outgoing_ring->write_index & 4095] = ((const unsigned char *)data)[offset];
            outgoing_ring->write_index = (unsigned short)((outgoing_ring->write_index + 1) & 4095);
        }
    }
    outgoing_ring->data[outgoing_ring->write_index & 4095] = 0xdf;
    outgoing_ring->write_index = (unsigned short)((outgoing_ring->write_index + 1) & 4095);

    reset_network_driver();

    while (network_receive_ring->read_index != network_receive_ring->write_index) {
        byte = network_receive_ring->data[network_receive_ring->read_index & 4095];
        network_receive_ring->read_index = (unsigned short)((network_receive_ring->read_index + 1) & 4095);

        if (byte == 0xd3) {
            unsigned char pkt_mode;
            unsigned short saved_read = network_receive_ring->read_index;
            int avail = (network_receive_ring->write_index - network_receive_ring->read_index) & 4095;
            if (avail < 7 + size) {
                /* Wait for complete frame; rewind 0xd3 */
                network_receive_ring->read_index = (unsigned short)((saved_read - 1) & 4095);
                break;
            }

            pkt_mode = network_receive_ring->data[saved_read & 4095];
            if (pkt_mode != (unsigned char)mode ||
                network_receive_ring->data[(saved_read + 6 + size) & 4095] != 0xdf) {
                continue;
            }
            network_receive_ring->read_index = (unsigned short)((saved_read + 1) & 4095);

            peer_id = (int)network_receive_ring->data[network_receive_ring->read_index & 4095];
            network_receive_ring->read_index = (unsigned short)((network_receive_ring->read_index + 1) & 4095);
            peer_id |= (int)network_receive_ring->data[network_receive_ring->read_index & 4095] << 8;
            network_receive_ring->read_index = (unsigned short)((network_receive_ring->read_index + 1) & 4095);
            peer_id |= (int)network_receive_ring->data[network_receive_ring->read_index & 4095] << 16;
            network_receive_ring->read_index = (unsigned short)((network_receive_ring->read_index + 1) & 4095);
            peer_id |= (int)network_receive_ring->data[network_receive_ring->read_index & 4095] << 24;
            network_receive_ring->read_index = (unsigned short)((network_receive_ring->read_index + 1) & 4095);

            peer_count_byte = network_receive_ring->data[network_receive_ring->read_index & 4095];
            network_receive_ring->read_index = (unsigned short)((network_receive_ring->read_index + 1) & 4095);

            index = 0;
            while (index < (int)network_peer_count && network_peer_ids[index] != peer_id)
                ++index;

            if (index == (int)network_peer_count && network_peer_count < 10) {
                network_peer_ids[index] = peer_id;
                network_peer_flags[index] = peer_count_byte;
                ++network_peer_count;
            } else if (index < 10) {
                network_peer_flags[index] = peer_count_byte;
            }

            if (size > 0 && index < 5) {
                for (offset = 0; offset < size; ++offset) {
                    network_peer_blocks[index][offset] =
                        network_receive_ring->data[network_receive_ring->read_index & 4095];
                    network_receive_ring->read_index =
                        (unsigned short)((network_receive_ring->read_index + 1) & 4095);
                }
            } else if (size > 0) {
                for (offset = 0; offset < size; ++offset) {
                    network_receive_ring->read_index =
                        (unsigned short)((network_receive_ring->read_index + 1) & 4095);
                }
            }

            /* Consume trailing 0xdf */
            network_receive_ring->read_index = (unsigned short)((network_receive_ring->read_index + 1) & 4095);
        } else if (byte == 0xc5) {
            unsigned char pkt_mode, pkt_end;
            unsigned short saved_read = network_receive_ring->read_index;
            int avail = (network_receive_ring->write_index - saved_read) & 4095;
            if (avail < 2) {
                network_receive_ring->read_index = (unsigned short)((saved_read - 1) & 4095);
                break;
            }
            pkt_mode = network_receive_ring->data[saved_read & 4095];
            pkt_end = network_receive_ring->data[(saved_read + 1) & 4095];
            if (pkt_end != 0xcf)
                continue;
            network_receive_ring->read_index = (unsigned short)((saved_read + 2) & 4095);
            if (pkt_mode == (unsigned char)mode && (int)network_peer_count == players) {
                return 0xff;
            }
        }
    }

    if ((int)network_peer_count == players) {
        int lowest = network_local_id;
        done = 1;
        for (index = 0; index < (int)network_peer_count; ++index) {
            if (network_peer_ids[index] < lowest)
                lowest = network_peer_ids[index];
            if (network_peer_ids[index] != network_local_id &&
                network_peer_flags[index] != network_peer_count) {
                done = 0;
            }
        }
        if (done && lowest == network_local_id) {
            unsigned char done_pkt[3];
            int repeat;
            done_pkt[0] = 0xc5;
            done_pkt[1] = (unsigned char)mode;
            done_pkt[2] = 0xcf;
            for (repeat = 0; repeat < 3; ++repeat) {
                send_udp_payload((unsigned char)network_port_latch, done_pkt, 3);
            }
            return 0xff;
        }
    }

    return network_peer_count;
}

int poll_network_sync(int mode, int players)
{
    return poll_network_sync_ex(mode, players, 0, 0);
}

int configure_network_players(int size, unsigned char **destinations)
{
    int index, peer, count;
    int own = 0;
    int original_ids[10];

    ensure_rings_initialized();
    network_transfer_size = size;
    count = (int)network_peer_count;
    if (count <= 0)
        return 0;

    for (index = 0; index < 10; ++index)
        network_player_map[index] = index;
    for (index = 0; index < count; ++index)
        original_ids[index] = network_peer_ids[index];

    sort_network_peers(0, count - 1);

    for (index = 0; index < count; ++index) {
        if (network_peer_ids[index] == network_local_id) {
            own = index;
        }
        for (peer = 0; peer < count; ++peer) {
            if (original_ids[peer] == network_peer_ids[index]) {
                network_player_map[index] = peer;
                if (size > 0 && destinations && destinations[index] &&
                    network_peer_ids[index] != network_local_id && peer < 5) {
                    memcpy(destinations[index], network_peer_blocks[peer], (size_t)size);
                }
                break;
            }
        }
    }

    network_receive_ring->write_index = 0;
    network_receive_ring->read_index = 0;
    network_control_ring->write_index = 0;
    network_control_ring->read_index = 0;
    return own;
}

/* Legacy serial/modem compatibility stubs (unused in UDP multiplayer) */
int open_ipx_network(void) { return initialize_network_driver(); }
void close_ipx_network(void) { net_udp_close(); }
int open_serial_network(void) { return 0; }
void close_serial_network(void) {}
int send_serial_bytes(const void *data, unsigned length) { (void)data; (void)length; return 0; }
int serial_bytes_available(void) { return 0; }
int read_serial_byte(void) { return -1; }
int detect_uart(unsigned port) { (void)port; return 0; }
int probe_serial_port(int port) { (void)port; return 0; }
int send_network_packet(const void *data, unsigned length)
{
    send_udp_payload((unsigned char)network_port_latch, (const unsigned char *)data, (int)length);
    return (int)length;
}
int receive_network_packet(void *buffer, unsigned max_length)
{
    (void)buffer;
    (void)max_length;
    return 0;
}

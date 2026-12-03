#include "drally.h"
#include "network.h"
#include "platform.h"
#include "net_udp.h"
#include "net_upnp.h"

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
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#ifdef __SWITCH__
#include <switch.h>
#elif defined(__vita__)
#include <psp2/net/netctl.h>
#elif defined(__PSP__)
#include <pspnet_apctl.h>
#include <pspnet_resolver.h>
#ifndef INADDR_NONE
#define INADDR_NONE ((in_addr_t)0xffffffffu)
#endif
#else
#include <ifaddrs.h>
#include <net/if.h>
#endif
typedef int net_socket_t;
#define NET_INVALID_SOCKET (-1)
#define net_close_socket close
#define net_getpid getpid
#endif

/* TCP data frame header:
 *   [0..3]  = "DRT1"
 *   [4]     = channel (network_port_latch)
 *   [5]     = packet type (0 = DATA)
 *   [6..7]  = payload length (uint16 big-endian)
 *   [8..17] = sender_id (10 bytes)
 */
#define DR_TCP_MAGIC0 'D'
#define DR_TCP_MAGIC1 'R'
#define DR_TCP_MAGIC2 'T'
#define DR_TCP_MAGIC3 '1'
#define DR_TCP_HDR_SIZE 18
#define DR_TCP_MAX_PAYLOAD 1384
#define DR_TCP_MAX_FRAME (DR_TCP_HDR_SIZE + DR_TCP_MAX_PAYLOAD)
#define DR_TCP_PKT_DATA 0

#define DR_TCP_MAX_CLIENTS 12
#define DR_TCP_RX_BUF_SIZE 8192
#define DR_TCP_TX_BUF_SIZE 32768
#define DR_TCP_RECONNECT_INTERVAL_MS 500ULL

/* UDP LAN discovery beacon:
 *   [0..3]  = "DRD1"
 *   [4]     = kind (1 = PROBE from LAN client, 2 = REPLY from host)
 *   [5..6]  = host TCP port (uint16 big-endian, set in REPLY)
 *   [7..16] = sender_id (10 bytes)
 */
#define DR_DISC_MAGIC0 'D'
#define DR_DISC_MAGIC1 'R'
#define DR_DISC_MAGIC2 'D'
#define DR_DISC_MAGIC3 '1'
#define DR_DISC_PKT_SIZE 17
#define DR_DISC_PROBE 1
#define DR_DISC_REPLY 2
#define DR_DISC_MCAST_ADDR "239.255.77.77"
#define DR_DISC_INTERVAL_MS 250ULL
#define DR_UDP_INUSE_INTERVAL_MS 250ULL

struct TcpConn {
    int active;
    int connecting;
    net_socket_t sock;
    struct sockaddr_in addr;
    unsigned char sender_id[10];
    unsigned char rx_buf[DR_TCP_RX_BUF_SIZE];
    int rx_len;
    unsigned char tx_buf[DR_TCP_TX_BUF_SIZE];
    int tx_len;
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

/* Transport state (TCP for reliable ordered data, UDP beacon for LAN discovery) */
static net_socket_t g_listen_sock = NET_INVALID_SOCKET;
static net_socket_t g_disc_sock = NET_INVALID_SOCKET;
static struct TcpConn g_clients[DR_TCP_MAX_CLIENTS];
static struct TcpConn g_client;
static int g_udp_mode = NET_UDP_MODE_NONE;
static unsigned short g_udp_port = DR_UDP_DEFAULT_PORT;
static struct sockaddr_in g_direct_host_addr;
static int g_has_direct_host = 0;
static int g_identity_ready = 0;
static uint64_t g_last_disc_ms = 0;
static uint64_t g_last_connect_try_ms = 0;
static uint64_t g_last_inuse_ms = 0;
static char g_last_host_spec[64] = "127.0.0.1";

#ifdef _WIN32
static int g_wsa_initialized = 0;
#endif

static int transport_is_open(void)
{
    return g_udp_mode != NET_UDP_MODE_NONE;
}

static int socket_would_block(void)
{
#ifdef _WIN32
    int err = WSAGetLastError();
    return err == WSAEWOULDBLOCK || err == WSAEINPROGRESS;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR || errno == EINPROGRESS;
#endif
}

static void configure_tcp_socket(net_socket_t s)
{
    int opt = 1;
    (void)setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&opt, sizeof(opt));
#ifdef SO_NOSIGPIPE
    (void)setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, (const char *)&opt, sizeof(opt));
#endif
}

static void tcp_conn_reset(struct TcpConn *c)
{
    if (c->active && c->sock != NET_INVALID_SOCKET) {
        net_close_socket(c->sock);
    }
    memset(c, 0, sizeof(*c));
    c->sock = NET_INVALID_SOCKET;
}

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
    seed ^= ((uint64_t)(uintptr_t)&g_listen_sock >> 3);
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
#elif defined(__PSP__)
    if (!platform_net_ensure_connected())
        return 0;
#endif
    return 1;
}

static void tcp_conn_flush(struct TcpConn *c)
{
    int flags = 0;
#ifdef MSG_NOSIGNAL
    flags = MSG_NOSIGNAL;
#endif
    if (!c->active || c->connecting || c->sock == NET_INVALID_SOCKET)
        return;

    while (c->tx_len > 0) {
        int sent = (int)send(c->sock, (const char *)c->tx_buf, (size_t)c->tx_len, flags);
        if (sent > 0) {
            if (sent < c->tx_len) {
                memmove(c->tx_buf, c->tx_buf + sent, (size_t)(c->tx_len - sent));
            }
            c->tx_len -= sent;
        } else if (sent < 0 && socket_would_block()) {
            break;
        } else {
            tcp_conn_reset(c);
            break;
        }
    }
}

static void tcp_conn_queue(struct TcpConn *c, const unsigned char *data, int len)
{
    if (!c->active || c->sock == NET_INVALID_SOCKET || len <= 0)
        return;

    if (c->tx_len + len > DR_TCP_TX_BUF_SIZE) {
        tcp_conn_flush(c);
        if (!c->active)
            return;
        if (c->tx_len + len > DR_TCP_TX_BUF_SIZE) {
            /* Peer is stalled and buffer is full; disconnect to avoid corrupting framing */
            tcp_conn_reset(c);
            return;
        }
    }

    memcpy(c->tx_buf + c->tx_len, data, (size_t)len);
    c->tx_len += len;
    if (!c->connecting) {
        tcp_conn_flush(c);
    }
}

static void tcp_conn_poll_connect(struct TcpConn *c)
{
    fd_set wfds, efds;
    struct timeval tv;
    int ready;

    if (!c->active || !c->connecting || c->sock == NET_INVALID_SOCKET)
        return;

    FD_ZERO(&wfds);
    FD_ZERO(&efds);
    FD_SET(c->sock, &wfds);
    FD_SET(c->sock, &efds);
    tv.tv_sec = 0;
    tv.tv_usec = 0;

#ifdef _WIN32
    ready = select(0, NULL, &wfds, &efds, &tv);
#else
    ready = select(c->sock + 1, NULL, &wfds, &efds, &tv);
#endif
    if (ready <= 0)
        return;

    {
        int so_err = 0;
#ifdef _WIN32
        int err_len = (int)sizeof(so_err);
#else
        socklen_t err_len = (socklen_t)sizeof(so_err);
#endif
        if (getsockopt(c->sock, SOL_SOCKET, SO_ERROR, (char *)&so_err, &err_len) != 0 || so_err != 0) {
            tcp_conn_reset(c);
            return;
        }
    }

    c->connecting = 0;
    tcp_conn_flush(c);
}

static int tcp_client_start_connect(const struct sockaddr_in *target, uint64_t now_ms)
{
    net_socket_t s;
    int rc;

    tcp_conn_reset(&g_client);
    g_last_connect_try_ms = now_ms;

    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == NET_INVALID_SOCKET)
        return 0;

    if (!socket_set_nonblocking(s)) {
        net_close_socket(s);
        return 0;
    }
    configure_tcp_socket(s);

    rc = connect(s, (const struct sockaddr *)target, sizeof(*target));
    if (rc == 0) {
        g_client.active = 1;
        g_client.connecting = 0;
        g_client.sock = s;
        g_client.addr = *target;
        return 1;
    }

    if (socket_would_block()) {
        g_client.active = 1;
        g_client.connecting = 1;
        g_client.sock = s;
        g_client.addr = *target;
        return 1;
    }

    net_close_socket(s);
    return 0;
}

static void send_disc_probe(uint64_t now_ms)
{
    unsigned char pkt[DR_DISC_PKT_SIZE];
    struct sockaddr_in dst;

    if (g_disc_sock == NET_INVALID_SOCKET || g_udp_mode != NET_UDP_MODE_LAN_CLIENT)
        return;
    if (g_client.active)
        return;
    if (g_last_disc_ms != 0 && now_ms < g_last_disc_ms + DR_DISC_INTERVAL_MS)
        return;

    g_last_disc_ms = now_ms;
    ensure_identity();

    pkt[0] = DR_DISC_MAGIC0;
    pkt[1] = DR_DISC_MAGIC1;
    pkt[2] = DR_DISC_MAGIC2;
    pkt[3] = DR_DISC_MAGIC3;
    pkt[4] = DR_DISC_PROBE;
    pkt[5] = 0;
    pkt[6] = 0;
    memcpy(pkt + 7, ipx_local_address, 10);

    memset(&dst, 0, sizeof(dst));
    dst.sin_family = AF_INET;
    dst.sin_port = htons(g_udp_port);

    /* Directed subnet broadcast (required on Nintendo Switch / multi-NIC hosts
     * where 255.255.255.255 is dropped or sent out the wrong interface). */
#ifdef __SWITCH__
    {
        u32 ip = 0, mask = 0, gw = 0, dns1 = 0, dns2 = 0;
        if (R_SUCCEEDED(nifmInitialize(NifmServiceType_User))) {
            if (R_SUCCEEDED(nifmGetCurrentIpConfigInfo(&ip, &mask, &gw, &dns1, &dns2)) &&
                ip != 0 && mask != 0) {
                struct in_addr mif;
                dst.sin_addr.s_addr = (in_addr_t)((ip & mask) | ~mask);
                (void)sendto(g_disc_sock, (const char *)pkt, DR_DISC_PKT_SIZE, 0,
                             (const struct sockaddr *)&dst, sizeof(dst));
                mif.s_addr = (in_addr_t)ip;
                (void)setsockopt(g_disc_sock, IPPROTO_IP, IP_MULTICAST_IF,
                                 (const char *)&mif, sizeof(mif));
            }
            nifmExit();
        }
    }
#elif defined(__vita__)
    {
        SceNetCtlInfo ip_info, mask_info;
        if (sceNetCtlInetGetInfo(SCE_NETCTL_INFO_GET_IP_ADDRESS, &ip_info) >= 0 &&
            sceNetCtlInetGetInfo(SCE_NETCTL_INFO_GET_NETMASK, &mask_info) >= 0) {
            in_addr_t ip = inet_addr(ip_info.ip_address);
            in_addr_t mask = inet_addr(mask_info.netmask);
            if (ip != INADDR_NONE && mask != INADDR_NONE && mask != 0) {
                dst.sin_addr.s_addr = (ip & mask) | ~mask;
                (void)sendto(g_disc_sock, (const char *)pkt, DR_DISC_PKT_SIZE, 0,
                             (const struct sockaddr *)&dst, sizeof(dst));
            }
        }
    }
#elif defined(__PSP__)
    {
        union SceNetApctlInfo ip_info, mask_info;
        if (sceNetApctlGetInfo(PSP_NET_APCTL_INFO_IP, &ip_info) >= 0 &&
            sceNetApctlGetInfo(PSP_NET_APCTL_INFO_SUBNETMASK, &mask_info) >= 0) {
            in_addr_t ip = inet_addr(ip_info.ip);
            in_addr_t mask = inet_addr(mask_info.subNetMask);
            if (ip != INADDR_NONE && mask != INADDR_NONE && mask != 0) {
                dst.sin_addr.s_addr = (ip & mask) | ~mask;
                (void)sendto(g_disc_sock, (const char *)pkt, DR_DISC_PKT_SIZE, 0,
                             (const struct sockaddr *)&dst, sizeof(dst));
            }
        }
    }
#elif defined(_WIN32)
    {
        INTERFACE_INFO ifaces[16];
        DWORD bytes = 0;
        if (WSAIoctl(g_disc_sock, SIO_GET_INTERFACE_LIST, NULL, 0,
                     ifaces, sizeof(ifaces), &bytes, NULL, NULL) == 0) {
            DWORD count = bytes / sizeof(INTERFACE_INFO);
            DWORD idx;
            for (idx = 0; idx < count; ++idx) {
                u_long flags = ifaces[idx].iiFlags;
                if ((flags & IFF_UP) && (flags & IFF_BROADCAST) && !(flags & IFF_LOOPBACK)) {
                    u_long ip = ifaces[idx].iiAddress.AddressIn.sin_addr.s_addr;
                    u_long mask = ifaces[idx].iiNetmask.AddressIn.sin_addr.s_addr;
                    if (ip != 0 && mask != 0) {
                        dst.sin_addr.s_addr = (ip & mask) | ~mask;
                        (void)sendto(g_disc_sock, (const char *)pkt, DR_DISC_PKT_SIZE, 0,
                                     (const struct sockaddr *)&dst, sizeof(dst));
                    }
                }
            }
        }
    }
#else
    {
        struct ifaddrs *ifaddr = NULL;
        if (getifaddrs(&ifaddr) == 0 && ifaddr) {
            struct ifaddrs *ifa;
            for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
                if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET)
                    continue;
                if (!(ifa->ifa_flags & IFF_UP) || !(ifa->ifa_flags & IFF_BROADCAST) ||
                    (ifa->ifa_flags & IFF_LOOPBACK))
                    continue;
                if (ifa->ifa_broadaddr && ifa->ifa_broadaddr->sa_family == AF_INET) {
                    dst.sin_addr = ((struct sockaddr_in *)ifa->ifa_broadaddr)->sin_addr;
                    (void)sendto(g_disc_sock, (const char *)pkt, DR_DISC_PKT_SIZE, 0,
                                 (const struct sockaddr *)&dst, sizeof(dst));
                }
            }
            freeifaddrs(ifaddr);
        }
    }
#endif

    /* UDP multicast discovery fallback */
    dst.sin_addr.s_addr = inet_addr(DR_DISC_MCAST_ADDR);
    (void)sendto(g_disc_sock, (const char *)pkt, DR_DISC_PKT_SIZE, 0,
                 (const struct sockaddr *)&dst, sizeof(dst));

    /* Limited broadcast fallback */
    dst.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    (void)sendto(g_disc_sock, (const char *)pkt, DR_DISC_PKT_SIZE, 0,
                 (const struct sockaddr *)&dst, sizeof(dst));

    /* Also probe loopback so two local instances discover each other on LAN */
    dst.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    (void)sendto(g_disc_sock, (const char *)pkt, DR_DISC_PKT_SIZE, 0,
                 (const struct sockaddr *)&dst, sizeof(dst));
}

static void pump_lan_discovery(uint64_t now_ms)
{
    unsigned char pkt[DR_DISC_PKT_SIZE];
    struct sockaddr_in from;
    int budget = 16;

    if (g_disc_sock == NET_INVALID_SOCKET)
        return;

    if (g_udp_mode == NET_UDP_MODE_LAN_CLIENT) {
        send_disc_probe(now_ms);
    }

    while (budget-- > 0) {
#ifdef _WIN32
        int from_len = sizeof(from);
        int n = recvfrom(g_disc_sock, (char *)pkt, sizeof(pkt), 0,
                         (struct sockaddr *)&from, &from_len);
#else
        socklen_t from_len = sizeof(from);
        ssize_t n = recvfrom(g_disc_sock, pkt, sizeof(pkt), 0,
                             (struct sockaddr *)&from, &from_len);
#endif
        if (n <= 0)
            break;
        if (n < DR_DISC_PKT_SIZE)
            continue;
        if (pkt[0] != DR_DISC_MAGIC0 || pkt[1] != DR_DISC_MAGIC1 ||
            pkt[2] != DR_DISC_MAGIC2 || pkt[3] != DR_DISC_MAGIC3) {
            continue;
        }
        if (memcmp(pkt + 7, ipx_local_address, 10) == 0)
            continue;

        if (g_udp_mode == NET_UDP_MODE_HOST && pkt[4] == DR_DISC_PROBE) {
            unsigned char reply[DR_DISC_PKT_SIZE];
            reply[0] = DR_DISC_MAGIC0;
            reply[1] = DR_DISC_MAGIC1;
            reply[2] = DR_DISC_MAGIC2;
            reply[3] = DR_DISC_MAGIC3;
            reply[4] = DR_DISC_REPLY;
            reply[5] = (unsigned char)((g_udp_port >> 8) & 0xff);
            reply[6] = (unsigned char)(g_udp_port & 0xff);
            memcpy(reply + 7, ipx_local_address, 10);
            (void)sendto(g_disc_sock, (const char *)reply, DR_DISC_PKT_SIZE, 0,
                         (const struct sockaddr *)&from, sizeof(from));
        } else if (g_udp_mode == NET_UDP_MODE_LAN_CLIENT && pkt[4] == DR_DISC_REPLY &&
                   !g_client.active) {
            unsigned short host_port = (unsigned short)(((unsigned)pkt[5] << 8) | pkt[6]);
            if (host_port == 0)
                host_port = g_udp_port;
            g_direct_host_addr = from;
            g_direct_host_addr.sin_port = htons(host_port);
            g_has_direct_host = 1;
            tcp_client_start_connect(&g_direct_host_addr, now_ms);
        }
    }
}

static void send_udp_payload(unsigned char channel, const unsigned char *payload, int payload_len)
{
    unsigned char frame[DR_TCP_MAX_FRAME];
    int total_len;
    int i;

    if (!transport_is_open() || payload_len <= 0)
        return;
    if (payload_len > DR_TCP_MAX_PAYLOAD)
        payload_len = DR_TCP_MAX_PAYLOAD;

    ensure_identity();

    frame[0] = DR_TCP_MAGIC0;
    frame[1] = DR_TCP_MAGIC1;
    frame[2] = DR_TCP_MAGIC2;
    frame[3] = DR_TCP_MAGIC3;
    frame[4] = channel;
    frame[5] = DR_TCP_PKT_DATA;
    frame[6] = (unsigned char)((payload_len >> 8) & 0xff);
    frame[7] = (unsigned char)(payload_len & 0xff);
    memcpy(frame + 8, ipx_local_address, 10);
    memcpy(frame + DR_TCP_HDR_SIZE, payload, (size_t)payload_len);
    total_len = DR_TCP_HDR_SIZE + payload_len;

    if (g_udp_mode == NET_UDP_MODE_HOST) {
        for (i = 0; i < DR_TCP_MAX_CLIENTS; ++i) {
            if (g_clients[i].active) {
                tcp_conn_queue(&g_clients[i], frame, total_len);
            }
        }
    } else if (g_client.active) {
        tcp_conn_queue(&g_client, frame, total_len);
    }
}

static void push_bytes_to_ring(struct NetworkRing *ring, const unsigned char *data, int len)
{
    int i;
    if (!ring || !data || len <= 0)
        return;
    for (i = 0; i < len; ++i) {
        ring->data[ring->write_index & 4095] = data[i];
        ++ring->write_index;
    }
}

static void accept_incoming_clients(void)
{
    int budget = 8;

    if (g_udp_mode != NET_UDP_MODE_HOST || g_listen_sock == NET_INVALID_SOCKET)
        return;

    while (budget-- > 0) {
        struct sockaddr_in peer_addr;
#ifdef _WIN32
        int peer_len = sizeof(peer_addr);
#else
        socklen_t peer_len = sizeof(peer_addr);
#endif
        net_socket_t s = accept(g_listen_sock, (struct sockaddr *)&peer_addr, &peer_len);
        int slot = -1;
        int i;

        if (s == NET_INVALID_SOCKET)
            break;

        for (i = 0; i < DR_TCP_MAX_CLIENTS; ++i) {
            if (!g_clients[i].active) {
                slot = i;
                break;
            }
        }

        if (slot < 0 || !socket_set_nonblocking(s)) {
            net_close_socket(s);
            continue;
        }

        configure_tcp_socket(s);
        tcp_conn_reset(&g_clients[slot]);
        g_clients[slot].active = 1;
        g_clients[slot].connecting = 0;
        g_clients[slot].sock = s;
        g_clients[slot].addr = peer_addr;
    }
}

static void relay_frame_to_other_clients(const unsigned char *frame, int total_len,
                                         int exclude_slot,
                                         const unsigned char sender_id[10])
{
    int i;
    if (g_udp_mode != NET_UDP_MODE_HOST)
        return;
    for (i = 0; i < DR_TCP_MAX_CLIENTS; ++i) {
        if (i == exclude_slot || !g_clients[i].active)
            continue;
        if (memcmp(g_clients[i].sender_id, sender_id, 10) == 0)
            continue;
        tcp_conn_queue(&g_clients[i], frame, total_len);
    }
}

static void deliver_frame_locally(unsigned char channel, const unsigned char sender_id[10],
                                  const unsigned char *payload, int payload_len,
                                  int route_to_peer_rings)
{
    if (channel != (unsigned char)network_port_latch)
        return;

    if (route_to_peer_rings) {
        int peer;
        int matched = 0;
        for (peer = 0; peer < 4; ++peer) {
            if (memcmp(ipx_peer_addresses[peer], sender_id, 10) == 0) {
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

static void tcp_conn_pump_rx(struct TcpConn *c, int client_slot, int route_to_peer_rings)
{
    int reads = 16;

    if (!c->active || c->connecting || c->sock == NET_INVALID_SOCKET)
        return;

    while (reads-- > 0 && c->active) {
        int space = DR_TCP_RX_BUF_SIZE - c->rx_len;
        int n;

        if (space <= 0) {
            tcp_conn_reset(c);
            break;
        }

        n = (int)recv(c->sock, (char *)(c->rx_buf + c->rx_len), (size_t)space, 0);
        if (n > 0) {
            c->rx_len += n;
            while (c->rx_len >= DR_TCP_HDR_SIZE) {
                unsigned short payload_len;
                int total_len;
                unsigned char channel;
                unsigned char sender_id[10];

                if (c->rx_buf[0] != DR_TCP_MAGIC0 || c->rx_buf[1] != DR_TCP_MAGIC1 ||
                    c->rx_buf[2] != DR_TCP_MAGIC2 || c->rx_buf[3] != DR_TCP_MAGIC3) {
                    tcp_conn_reset(c);
                    return;
                }

                payload_len = (unsigned short)(((unsigned)c->rx_buf[6] << 8) | c->rx_buf[7]);
                if (payload_len == 0 || payload_len > DR_TCP_MAX_PAYLOAD) {
                    tcp_conn_reset(c);
                    return;
                }

                total_len = DR_TCP_HDR_SIZE + (int)payload_len;
                if (c->rx_len < total_len)
                    break;

                channel = c->rx_buf[4];
                memcpy(sender_id, c->rx_buf + 8, 10);
                memcpy(c->sender_id, sender_id, 10);

                if (c->rx_buf[5] == DR_TCP_PKT_DATA &&
                    memcmp(sender_id, ipx_local_address, 10) != 0) {
                    if (g_udp_mode == NET_UDP_MODE_HOST) {
                        relay_frame_to_other_clients(c->rx_buf, total_len, client_slot, sender_id);
                    }
                    deliver_frame_locally(channel, sender_id,
                                          c->rx_buf + DR_TCP_HDR_SIZE, (int)payload_len,
                                          route_to_peer_rings);
                }

                if (total_len < c->rx_len) {
                    memmove(c->rx_buf, c->rx_buf + total_len, (size_t)(c->rx_len - total_len));
                }
                c->rx_len -= total_len;
            }
        } else if (n == 0) {
            /* Clean peer disconnect */
            tcp_conn_reset(c);
            break;
        } else {
            if (!socket_would_block()) {
                tcp_conn_reset(c);
            }
            break;
        }
    }
}

static void pump_udp_incoming(int route_to_peer_rings)
{
    uint64_t now_ms;
    int i;

    if (!transport_is_open())
        return;

    ensure_rings_initialized();
    ensure_identity();
    now_ms = SDL_GetTicks64();

    pump_lan_discovery(now_ms);

    if (g_udp_mode == NET_UDP_MODE_HOST) {
        accept_incoming_clients();
        for (i = 0; i < DR_TCP_MAX_CLIENTS; ++i) {
            if (!g_clients[i].active)
                continue;
            tcp_conn_flush(&g_clients[i]);
            tcp_conn_pump_rx(&g_clients[i], i, route_to_peer_rings);
        }
    } else {
        if (!g_client.active && network_port_latch == 0) {
            if (g_udp_mode == NET_UDP_MODE_DIRECT_CLIENT && g_has_direct_host) {
                if (now_ms >= g_last_connect_try_ms + DR_TCP_RECONNECT_INTERVAL_MS) {
                    tcp_client_start_connect(&g_direct_host_addr, now_ms);
                }
            } else if (g_udp_mode == NET_UDP_MODE_LAN_CLIENT) {
                g_has_direct_host = 0;
            }
        }
        if (g_client.active) {
            if (g_client.connecting) {
                tcp_conn_poll_connect(&g_client);
            }
            if (g_client.active && !g_client.connecting) {
                tcp_conn_flush(&g_client);
                tcp_conn_pump_rx(&g_client, -1, route_to_peer_rings);
            }
        }
    }
}

static void flush_outgoing_ring_now(void)
{
    unsigned char chunk[DR_TCP_MAX_PAYLOAD];
    int count = 0;

    ensure_rings_initialized();
    if (!transport_is_open()) {
        outgoing_ring->read_index = outgoing_ring->write_index;
        return;
    }

    while (outgoing_ring->read_index != outgoing_ring->write_index) {
        chunk[count++] = outgoing_ring->data[outgoing_ring->read_index & 4095];
        ++outgoing_ring->read_index;
        if (count == DR_TCP_MAX_PAYLOAD) {
            send_udp_payload((unsigned char)network_port_latch, chunk, count);
            count = 0;
        }
    }
    if (count > 0) {
        send_udp_payload((unsigned char)network_port_latch, chunk, count);
    }
}

/* Public network lifecycle API */

static int open_discovery_socket(int bind_fixed_port, unsigned short port)
{
    struct sockaddr_in bind_addr;
    int opt = 1;
    net_socket_t s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (s == NET_INVALID_SOCKET)
        return 0;

    (void)setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));
    (void)setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char *)&opt, sizeof(opt));

    memset(&bind_addr, 0, sizeof(bind_addr));
    bind_addr.sin_family = AF_INET;
    bind_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    bind_addr.sin_port = bind_fixed_port ? htons(port) : 0;

    if (bind(s, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) != 0 ||
        !socket_set_nonblocking(s)) {
        net_close_socket(s);
        return 0;
    }

    if (bind_fixed_port) {
        struct ip_mreq mreq;
        memset(&mreq, 0, sizeof(mreq));
        mreq.imr_multiaddr.s_addr = inet_addr(DR_DISC_MCAST_ADDR);
        mreq.imr_interface.s_addr = htonl(INADDR_ANY);
#ifdef __SWITCH__
        {
            u32 ip = 0, mask = 0, gw = 0, dns1 = 0, dns2 = 0;
            if (R_SUCCEEDED(nifmInitialize(NifmServiceType_User))) {
                if (R_SUCCEEDED(nifmGetCurrentIpConfigInfo(&ip, &mask, &gw, &dns1, &dns2)) &&
                    ip != 0) {
                    mreq.imr_interface.s_addr = (in_addr_t)ip;
                }
                nifmExit();
            }
        }
#endif
        (void)setsockopt(s, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                         (const char *)&mreq, sizeof(mreq));
    }

    g_disc_sock = s;
    return 1;
}

int net_udp_start_host(unsigned short port)
{
    struct sockaddr_in bind_addr;
    int opt = 1;

    if (port == 0)
        port = DR_UDP_DEFAULT_PORT;

    net_udp_close();
    if (!net_platform_init())
        return 0;

    ensure_rings_initialized();
    ensure_identity();

    g_listen_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (g_listen_sock == NET_INVALID_SOCKET)
        return 0;

    (void)setsockopt(g_listen_sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    memset(&bind_addr, 0, sizeof(bind_addr));
    bind_addr.sin_family = AF_INET;
    bind_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    bind_addr.sin_port = htons(port);

    if (bind(g_listen_sock, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) != 0 ||
        listen(g_listen_sock, 8) != 0 ||
        !socket_set_nonblocking(g_listen_sock)) {
        net_close_socket(g_listen_sock);
        g_listen_sock = NET_INVALID_SOCKET;
        return 0;
    }

    /* Best-effort UDP LAN discovery responder on the same port */
    (void)open_discovery_socket(1, port);

    g_udp_port = port;
    g_udp_mode = NET_UDP_MODE_HOST;
    g_has_direct_host = 0;
    g_last_disc_ms = 0;
    g_last_inuse_ms = 0;
    network_transport_active = 1;
    clear_all_rings();
    return 1;
}

int net_udp_start_lan_client(unsigned short port)
{
    if (port == 0)
        port = DR_UDP_DEFAULT_PORT;

    net_udp_close();
    if (!net_platform_init())
        return 0;

    ensure_rings_initialized();
    ensure_identity();

    if (!open_discovery_socket(0, port))
        return 0;

    g_udp_port = port;
    g_udp_mode = NET_UDP_MODE_LAN_CLIENT;
    g_has_direct_host = 0;
    g_last_disc_ms = 0;
    g_last_connect_try_ms = 0;
    g_last_inuse_ms = 0;
    network_transport_active = 1;
    clear_all_rings();
    send_disc_probe(SDL_GetTicks64());
    return 1;
}

int net_udp_start_direct_client(const char *host_spec)
{
    char host_buf[128];
    const char *colon;
    unsigned short port = DR_UDP_DEFAULT_PORT;
    struct sockaddr_in target;
#ifndef __PSP__
    char port_buf[16];
    struct addrinfo hints, *res = NULL;
#endif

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

#ifdef __PSP__
    memset(&target, 0, sizeof(target));
    target.sin_family = AF_INET;
    target.sin_port = htons(port);
    target.sin_addr.s_addr = inet_addr(host_buf);
    if (target.sin_addr.s_addr == INADDR_NONE) {
        int rid = -1;
        char res_buf[1024];
        if (sceNetResolverCreate(&rid, res_buf, sizeof(res_buf)) < 0)
            return 0;
        if (sceNetResolverStartNtoA(rid, host_buf, &target.sin_addr, 2, 3) < 0) {
            sceNetResolverDelete(rid);
            return 0;
        }
        sceNetResolverDelete(rid);
    }
#else
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    snprintf(port_buf, sizeof(port_buf), "%u", (unsigned)port);

    if (getaddrinfo(host_buf, port_buf, &hints, &res) != 0 || !res)
        return 0;

    memcpy(&target, res->ai_addr, sizeof(target));
    freeaddrinfo(res);
#endif

    net_udp_close();
    ensure_rings_initialized();
    ensure_identity();

    g_udp_port = port;
    g_udp_mode = NET_UDP_MODE_DIRECT_CLIENT;
    g_direct_host_addr = target;
    g_has_direct_host = 1;
    g_last_disc_ms = 0;
    g_last_connect_try_ms = 0;
    g_last_inuse_ms = 0;
    network_transport_active = 1;
    clear_all_rings();
    (void)tcp_client_start_connect(&g_direct_host_addr, SDL_GetTicks64());
    return 1;
}

void net_udp_close(void)
{
    int i;

    net_upnp_stop();
    disable_network_timer();
    if (g_listen_sock != NET_INVALID_SOCKET) {
        net_close_socket(g_listen_sock);
        g_listen_sock = NET_INVALID_SOCKET;
    }
    if (g_disc_sock != NET_INVALID_SOCKET) {
        net_close_socket(g_disc_sock);
        g_disc_sock = NET_INVALID_SOCKET;
    }
    for (i = 0; i < DR_TCP_MAX_CLIENTS; ++i) {
        tcp_conn_reset(&g_clients[i]);
    }
    tcp_conn_reset(&g_client);
    g_udp_mode = NET_UDP_MODE_NONE;
    g_has_direct_host = 0;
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
    return transport_is_open();
}

void shutdown_network_transport(void)
{
    net_udp_close();
}

int initialize_network_driver(void)
{
    ensure_rings_initialized();
    ensure_identity();
    if (!transport_is_open()) {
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
     * Keep the TCP sockets open across channel switches; full teardown
     * happens in net_udp_close() (called by leave_multiplayer_menu / app exit).
     */
    disable_network_timer();
    clear_all_rings();
}

void reset_network_driver(void)
{
    if (!transport_is_open())
        return;
    flush_outgoing_ring_now();
    pump_udp_incoming(0);
}

void flush_network_output(void)
{
    if (!transport_is_open())
        return;
    flush_outgoing_ring_now();
}

void poll_network_input(void)
{
    if (!transport_is_open())
        return;
    pump_udp_incoming(1);
}

void send_network_byte(unsigned char b)
{
    if (!transport_is_open())
        return;
    send_udp_payload((unsigned char)network_port_latch, &b, 1);
}

void reset_network_message_counter(int value, int port)
{
    unsigned char frame[9];
    uint64_t now_ms;

    if (!transport_is_open() || port <= 0)
        return;

    now_ms = SDL_GetTicks64();
    if (g_last_inuse_ms != 0 && now_ms < g_last_inuse_ms + DR_UDP_INUSE_INTERVAL_MS)
        return;
    g_last_inuse_ms = now_ms;

    /* Framed kind=18 message on lobby channel 0: [port-1, value] */
    frame[0] = (unsigned char)(18 * 10);
    frame[1] = (unsigned char)(18 * 10 + 1);
    frame[2] = (unsigned char)(port - 1);
    frame[3] = (unsigned char)value;
    frame[4] = 2;
    frame[5] = (unsigned char)(18 * 10 + 2);
    frame[6] = (unsigned char)(18 * 10 + 3);
    send_udp_payload(0, frame, 7);
}

void wait_network_drain(void)
{
    int step;
    flush_network_output();
    for (step = 0; step < 5; ++step) {
        if (g_udp_mode == NET_UDP_MODE_HOST) {
            int i;
            for (i = 0; i < DR_TCP_MAX_CLIENTS; ++i)
                tcp_conn_flush(&g_clients[i]);
        } else if (g_client.active) {
            tcp_conn_flush(&g_client);
        }
        platform_delay_ms(10);
    }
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
    ++outgoing_ring->write_index;
    outgoing_ring->data[outgoing_ring->write_index & 4095] = (unsigned char)mode;
    ++outgoing_ring->write_index;
    outgoing_ring->data[outgoing_ring->write_index & 4095] = (unsigned char)network_local_id;
    ++outgoing_ring->write_index;
    outgoing_ring->data[outgoing_ring->write_index & 4095] = (unsigned char)(network_local_id >> 8);
    ++outgoing_ring->write_index;
    outgoing_ring->data[outgoing_ring->write_index & 4095] = (unsigned char)(network_local_id >> 16);
    ++outgoing_ring->write_index;
    outgoing_ring->data[outgoing_ring->write_index & 4095] = (unsigned char)(network_local_id >> 24);
    ++outgoing_ring->write_index;
    outgoing_ring->data[outgoing_ring->write_index & 4095] = network_peer_count;
    ++outgoing_ring->write_index;
    if (size > 0 && data) {
        for (offset = 0; offset < size; ++offset) {
            outgoing_ring->data[outgoing_ring->write_index & 4095] = ((const unsigned char *)data)[offset];
            ++outgoing_ring->write_index;
        }
    }
    outgoing_ring->data[outgoing_ring->write_index & 4095] = 0xdf;
    ++outgoing_ring->write_index;

    reset_network_driver();

    while (network_receive_ring->read_index != network_receive_ring->write_index) {
        byte = network_receive_ring->data[network_receive_ring->read_index & 4095];
        ++network_receive_ring->read_index;

        if (byte == 0xd3) {
            unsigned char pkt_mode;
            unsigned short saved_read = network_receive_ring->read_index;
            int avail = (unsigned short)(network_receive_ring->write_index - saved_read);
            if (avail < 7 + size) {
                /* Wait for complete frame; rewind 0xd3 */
                network_receive_ring->read_index = (unsigned short)(saved_read - 1);
                break;
            }

            pkt_mode = network_receive_ring->data[saved_read & 4095];
            if (pkt_mode != (unsigned char)mode ||
                network_receive_ring->data[(saved_read + 6 + size) & 4095] != 0xdf) {
                continue;
            }
            network_receive_ring->read_index = (unsigned short)(saved_read + 1);

            peer_id = (int)network_receive_ring->data[network_receive_ring->read_index & 4095];
            ++network_receive_ring->read_index;
            peer_id |= (int)network_receive_ring->data[network_receive_ring->read_index & 4095] << 8;
            ++network_receive_ring->read_index;
            peer_id |= (int)network_receive_ring->data[network_receive_ring->read_index & 4095] << 16;
            ++network_receive_ring->read_index;
            peer_id |= (int)network_receive_ring->data[network_receive_ring->read_index & 4095] << 24;
            ++network_receive_ring->read_index;

            peer_count_byte = network_receive_ring->data[network_receive_ring->read_index & 4095];
            ++network_receive_ring->read_index;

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
                    ++network_receive_ring->read_index;
                }
            } else if (size > 0) {
                network_receive_ring->read_index =
                    (unsigned short)(network_receive_ring->read_index + size);
            }

            /* Consume trailing 0xdf */
            ++network_receive_ring->read_index;
        } else if (byte == 0xc5) {
            unsigned char pkt_mode, pkt_end;
            unsigned short saved_read = network_receive_ring->read_index;
            int avail = (unsigned short)(network_receive_ring->write_index - saved_read);
            if (avail < 2) {
                network_receive_ring->read_index = (unsigned short)(saved_read - 1);
                break;
            }
            pkt_mode = network_receive_ring->data[saved_read & 4095];
            pkt_end = network_receive_ring->data[(saved_read + 1) & 4095];
            if (pkt_end != 0xcf)
                continue;
            network_receive_ring->read_index = (unsigned short)(saved_read + 2);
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

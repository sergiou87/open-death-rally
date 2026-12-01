#ifndef PLATFORM_NET_UDP_H
#define PLATFORM_NET_UDP_H

#define DR_UDP_DEFAULT_PORT 21300

enum NetUdpMode {
    NET_UDP_MODE_NONE = 0,
    NET_UDP_MODE_HOST = 1,
    NET_UDP_MODE_LAN_CLIENT = 2,
    NET_UDP_MODE_DIRECT_CLIENT = 3
};

int net_udp_start_host(unsigned short port);
int net_udp_start_lan_client(unsigned short port);
int net_udp_start_direct_client(const char *host_spec);
void net_udp_close(void);
int net_udp_get_mode(void);
unsigned short net_udp_get_port(void);
const char *net_udp_get_last_host(void);

#endif

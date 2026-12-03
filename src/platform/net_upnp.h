#ifndef PLATFORM_NET_UPNP_H
#define PLATFORM_NET_UPNP_H

enum NetUpnpStatus {
    NET_UPNP_STATUS_IDLE = 0,
    NET_UPNP_STATUS_SEARCHING = 1,
    NET_UPNP_STATUS_MAPPED = 2,
    NET_UPNP_STATUS_FAILED = 3
};

void net_upnp_set_enabled(int enabled);
int net_upnp_is_enabled(void);

void net_upnp_start(unsigned short port);
void net_upnp_stop(void);

int net_upnp_get_status(void);
void net_upnp_get_external_ip(char *out_buf, int out_size);

#endif

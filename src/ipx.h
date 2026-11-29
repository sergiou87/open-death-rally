#ifndef IPX_H
#define IPX_H

#pragma pack(__push,1)
struct IpxAddress {
    unsigned char network_node[10];
    unsigned short socket;
};

struct IpxPacketHeader {
    unsigned short checksum;
    unsigned short length;
    unsigned char hops;
    unsigned char type;
    struct IpxAddress destination;
    struct IpxAddress source;
};

struct IpxFragment {
    unsigned address; /* Real-mode 16:16 pointer. */
    unsigned short size;
};

struct IpxEventControlBlock {
    unsigned link_address;
    unsigned service_routine;
    unsigned char in_use, completion;
    unsigned short socket;
    unsigned char ipx_workspace[4];
    unsigned char driver_workspace[12];
    unsigned char immediate_address[6];
    unsigned short fragment_count;
    struct IpxFragment fragments[2];
};
#pragma pack(__pop)

extern struct IpxPacketHeader __far *volatile ipx_packets[16];
extern struct IpxEventControlBlock __far *volatile ipx_event_blocks[16];
extern unsigned char __far *ipx_payloads[16];
extern struct IpxEventControlBlock __far *ipx_send_event;
extern unsigned char __far *ipx_send_payload;
extern struct IpxPacketHeader __far *ipx_send_header;
extern struct IpxEventControlBlock *ipx_broadcast_event;
extern unsigned char *ipx_broadcast_payload;
extern unsigned ipx_socket_offset;
extern int ipx_broadcast_counter;
extern unsigned char *ipx_local_address;
extern unsigned char ipx_peer_addresses[4][10];
extern int ipx_payload_limit;
int ipx_packet_from_local(int packet);
int ipx_find_source_peer(int packet);
void cancel_ipx_events(void);
void send_ipx_packet(void);
void listen_ipx_event(int packet);

#endif

#ifndef NETDOS_H
#define NETDOS_H

#include <i86.h>
#include "dpmi.h"

extern struct SREGS ipx_segments;
extern union REGS ipx_regs;
extern unsigned serial_saved_rm_segment, serial_saved_rm_offset;
extern unsigned serial_saved_pm_selector, serial_saved_pm_offset;
unsigned allocate_dos_memory(unsigned size, unsigned *selector);
int detect_ipx_driver(void);

extern struct RealModeCallFrame ipx_call_frame;
extern struct RealModeCallFrame ipx_send_frame;
extern struct RealModeCallFrame ipx_broadcast_frame;
extern void *real_call_address;
extern unsigned real_call_selector;
void simulate_ipx_interrupt(void);

extern unsigned serial_isr_selector, serial_control_selector, serial_drain_selector;
extern unsigned network_receive_selector, incoming_ring_selectors[4], outgoing_ring_selector;
extern unsigned ipx_local_address_selector, ipx_send_event_selector;
extern unsigned ipx_broadcast_event_selector, ipx_send_header_selector;
extern unsigned ipx_send_payload_selector, ipx_broadcast_payload_selector;
extern unsigned ipx_event_selectors[16], ipx_packet_selectors[16], ipx_payload_selectors[16];

extern unsigned char *serial_isr_code;
int initialize_ipx_events(void);
void initialize_uart(unsigned port, unsigned irq, unsigned baud);

#endif

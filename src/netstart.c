#include "netdos.h"
#include "network.h"
#include <conio.h>
#include <dos.h>
#include <string.h>
#include "ipx.h"
#include "drally.h"
#include "dpmi.h"
#include <i86.h>
#include "ipxint.h"
#include "blit.h"

unsigned allocate_dos_memory(unsigned size, unsigned *selector)
{
    union REGS regs;

    regs.x.eax = DPMI_ALLOC_DOS_MEMORY;
    regs.x.ebx = (size + 15) >> 4;
    int386(INT_DPMI, &regs, &regs);
    *selector = regs.x.edx;
    if (regs.x.cflag) {
        return 0;
    }
    return (regs.x.eax & 65535) << 4;
}

void free_dos_memory(unsigned *selector)
{
    ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
    ipx_regs.x.edx = *selector;
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
}


int detect_uart(unsigned port)
{
    unsigned deadline;

    probe_uart(port);
    deadline = *(volatile unsigned *)0x46c + 1;
    while (deadline > *(volatile unsigned *)0x46c) {
    }
    return probe_uart(port);
}

int probe_uart(unsigned port)
{
    unsigned control, scratch, fifo;

    control = inp(port + UART_MCR);
    outp(port + UART_MCR, 0x10);
    if (inp(port + UART_MSR) & 0xf0) {
        return 0;
    }
    outp(port + UART_MCR, 0x1f);
    if ((inp(port + UART_MSR) & 0xf0) != 0xf0) {
        return 0;
    }
    outp(port + UART_MCR, control);
    scratch = inp(port + UART_SCR);
    outp(port + UART_SCR, 0x55);
    if (inp(port + UART_SCR) != 0x55) {
        return 1;
    }
    outp(port + UART_SCR, 0xaa);
    if (inp(port + UART_SCR) != 0xaa) {
        return 1;
    }
    outp(port + UART_SCR, scratch);
    outp(port + UART_FCR, 1);
    fifo = inp(port + UART_IIR);
    outp(port + UART_FCR, 0);
    if (!(fifo & 0x80)) {
        return 2;
    }
    if (!(fifo & 0x40)) {
        return 3;
    }
    return 4;
}

int initialize_network_driver(void)
{
    int packet;
    struct dostime_t time;
    unsigned char *memory;
    unsigned socket;

    if (network_io_mode == 1 || network_io_mode == 3 || network_io_mode == 4) {
        serial_isr_code = (unsigned char *)allocate_dos_memory(500, &serial_isr_selector);
        if (!serial_isr_code) {
            multiplayer_error = 100;
            network_io_mode = 0;
            return 0;
        }
        network_control_ring = (struct NetworkRing *)allocate_dos_memory(4100, &serial_control_selector);
        if (!network_control_ring) {
            multiplayer_error = 100;
            network_io_mode = 0;
            return 0;
        }
        network_drain_ring = (struct NetworkRing *)allocate_dos_memory(4100, &serial_drain_selector);
        if (!network_drain_ring) {
            multiplayer_error = 100;
            network_io_mode = 0;
            return 0;
        }
    }
    network_receive_ring = (struct NetworkRing *)allocate_dos_memory(4100, &network_receive_selector);
    if (!network_receive_ring) {
        multiplayer_error = 100;
        network_io_mode = 0;
        return 0;
    }
    incoming_rings[0] = (struct NetworkRing *)allocate_dos_memory(4100, &incoming_ring_selectors[0]);
    if (!incoming_rings[0]) {
        multiplayer_error = 100;
        network_io_mode = 0;
        return 0;
    }
    incoming_rings[1] = (struct NetworkRing *)allocate_dos_memory(4100, &incoming_ring_selectors[1]);
    if (!incoming_rings[1]) {
        multiplayer_error = 100;
        network_io_mode = 0;
        return 0;
    }
    incoming_rings[2] = (struct NetworkRing *)allocate_dos_memory(4100, &incoming_ring_selectors[2]);
    if (!incoming_rings[2]) {
        multiplayer_error = 100;
        network_io_mode = 0;
        return 0;
    }
    incoming_rings[3] = (struct NetworkRing *)allocate_dos_memory(4100, &incoming_ring_selectors[3]);
    if (!incoming_rings[3]) {
        multiplayer_error = 100;
        network_io_mode = 0;
        return 0;
    }
    outgoing_ring = (struct NetworkRing *)allocate_dos_memory(4100, &outgoing_ring_selector);
    if (!outgoing_ring) {
        multiplayer_error = 100;
        network_io_mode = 0;
        return 0;
    }
    network_receive_ring->write_index = 0;
    network_receive_ring->read_index = 0;
    incoming_rings[0]->write_index = 0;
    incoming_rings[0]->read_index = 0;
    incoming_rings[1]->write_index = 0;
    incoming_rings[1]->read_index = 0;
    incoming_rings[2]->write_index = 0;
    incoming_rings[2]->read_index = 0;
    incoming_rings[3]->write_index = 0;
    incoming_rings[3]->read_index = 0;
    outgoing_ring->write_index = 0;
    outgoing_ring->read_index = 0;
    memset(network_receive_ring->data, 0, 4096);
    memset(incoming_rings[0]->data, 0, 4096);
    memset(incoming_rings[1]->data, 0, 4096);
    memset(incoming_rings[2]->data, 0, 4096);
    memset(incoming_rings[3]->data, 0, 4096);
    memset(outgoing_ring->data, 0, 4096);
    if (network_io_mode == 1 || network_io_mode == 3 || network_io_mode == 4) {
        multiplayer_error = 0;
        initialize_uart(network_serial_port, network_serial_irq, network_serial_baud);
        if (multiplayer_error > 0) {
            network_io_mode = 0;
            return 0;
        }
    }
    if (network_io_mode == 2) {
        ipx_local_address = (unsigned char *)allocate_dos_memory(16, &ipx_local_address_selector);
        if (!ipx_local_address) {
            multiplayer_error = 100;
            network_io_mode = 0;
            return 0;
        }
        if (!(ipx_send_event = (struct IpxEventControlBlock *)allocate_dos_memory(64, &ipx_send_event_selector))) {
            multiplayer_error = 100;
            network_io_mode = 0;
            return 0;
        }
        ipx_broadcast_event = (struct IpxEventControlBlock *)allocate_dos_memory(64, &ipx_broadcast_event_selector);
        if (!ipx_broadcast_event) {
            multiplayer_error = 100;
            network_io_mode = 0;
            return 0;
        }
        if (!(ipx_send_header = (struct IpxPacketHeader *)allocate_dos_memory(64, &ipx_send_header_selector))) {
            multiplayer_error = 100;
            network_io_mode = 0;
            return 0;
        }
        if (!(ipx_send_payload = (unsigned char *)allocate_dos_memory(2000, &ipx_send_payload_selector))) {
            multiplayer_error = 100;
            network_io_mode = 0;
            return 0;
        }
        ipx_broadcast_payload = (unsigned char *)allocate_dos_memory(10, &ipx_broadcast_payload_selector);
        if (!ipx_broadcast_payload) {
            multiplayer_error = 100;
            network_io_mode = 0;
            return 0;
        }
        for (packet = 0; packet <= 15; ++packet) {
            struct IpxEventControlBlock __far *allocated;
            int displacement;
            unsigned address;

            address = allocate_dos_memory(64, &ipx_event_selectors[packet]);
            displacement = packet * sizeof(ipx_event_blocks[0]);
            *(struct IpxEventControlBlock __far *volatile *)
                ((unsigned char *)ipx_event_blocks + displacement) =
                    (struct IpxEventControlBlock *)address;
            allocated = *(struct IpxEventControlBlock __far *volatile *)
                ((unsigned char *)ipx_event_blocks + displacement);
            if (!allocated) {
                multiplayer_error = 100;
                network_io_mode = 0;
                return 0;
            }
        }
        for (packet = 0; packet <= 15; ++packet) {
            struct IpxPacketHeader __far *allocated;

            ipx_packets[packet] = (struct IpxPacketHeader *)allocate_dos_memory(64, &ipx_packet_selectors[packet]);
            allocated = ipx_packets[packet];
            if (!allocated) {
                multiplayer_error = 100;
                network_io_mode = 0;
                return 0;
            }
        }
        for (packet = 0; packet <= 15; ++packet) {
            if (!(ipx_payloads[packet] = (unsigned char *)allocate_dos_memory(2000, &ipx_payload_selectors[packet]))) {
                multiplayer_error = 100;
                network_io_mode = 0;
                return 0;
            }
        }
        multiplayer_error = 0;
        initialize_ipx_events();
        if (multiplayer_error > 0) {
            network_io_mode = 0;
            return 0;
        }
        memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
        ipx_call_frame.es = ((unsigned)ipx_local_address >> 4) & 0xffff;
        ipx_call_frame.ebx = 9;
        simulate_ipx_interrupt();
        multiplayer_error = 0;
        socket = swap_network_word(ipx_socket_offset + 0x5000 + network_port_latch);
        memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
        ipx_call_frame.edx = (short)socket;
        ipx_call_frame.ebx = 0;
        simulate_ipx_interrupt();
        if (ipx_call_frame.eax == 0xfe)
            multiplayer_error = 102;
        if (multiplayer_error > 0) {
            network_io_mode = 0;
            return 0;
        }
        for (packet = 0; packet <= 15; ++packet) {
            listen_ipx_event(packet);
            ipx_event_blocks[packet]->in_use = 0xfe;
        }
    }
    _dos_gettime(&time);
    network_local_id = time.hour << 24;
    network_local_id += time.minute << 16;
    network_local_id += time.second << 8;
    network_local_id += time.hsecond;
    memory = 0;
    for (packet = 0; packet < 30000; ++packet) {
        memory += 2;
        network_local_id += *memory;
    }
    for (packet = 1; packet < 10; ++packet)
        network_peer_ids[packet] = 0;
    network_peer_ids[0] = network_local_id;
    return 1;
}

void shutdown_multiplayer(void)
{
    int packet;
    unsigned socket;

    if (network_io_mode == 1 || network_io_mode == 3 || network_io_mode == 4) {
        shutdown_uart(network_serial_port, network_serial_irq);
        ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
        ipx_regs.x.edx = serial_isr_selector;
        int386(INT_DPMI, &ipx_regs, &ipx_regs);
        ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
        ipx_regs.x.edx = serial_control_selector;
        int386(INT_DPMI, &ipx_regs, &ipx_regs);
        ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
        ipx_regs.x.edx = serial_drain_selector;
        int386(INT_DPMI, &ipx_regs, &ipx_regs);
    }
    if (network_io_mode == 2) {
        cancel_ipx_events();
        socket = swap_network_word(ipx_socket_offset + 0x5000 + network_port_latch);
        memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
        ipx_call_frame.edx = (short)socket;
        ipx_call_frame.ebx = 1;
        simulate_ipx_interrupt();
        ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
        ipx_regs.x.edx = ipx_local_address_selector;
        int386(INT_DPMI, &ipx_regs, &ipx_regs);
        ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
        ipx_regs.x.edx = ipx_send_event_selector;
        int386(INT_DPMI, &ipx_regs, &ipx_regs);
        ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
        ipx_regs.x.edx = ipx_broadcast_event_selector;
        int386(INT_DPMI, &ipx_regs, &ipx_regs);
        ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
        ipx_regs.x.edx = ipx_send_header_selector;
        int386(INT_DPMI, &ipx_regs, &ipx_regs);
        ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
        ipx_regs.x.edx = ipx_send_payload_selector;
        int386(INT_DPMI, &ipx_regs, &ipx_regs);
        ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
        ipx_regs.x.edx = ipx_broadcast_payload_selector;
        int386(INT_DPMI, &ipx_regs, &ipx_regs);
        for (packet = 0; packet <= 15; ++packet) {
            unsigned *selector = ipx_event_selectors + packet;

            ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
            ipx_regs.x.edx = *selector;
            int386(INT_DPMI, &ipx_regs, &ipx_regs);
        }
        for (packet = 0; packet <= 15; ++packet) {
            unsigned *selector = ipx_packet_selectors + packet;

            ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
            ipx_regs.x.edx = *selector;
            int386(INT_DPMI, &ipx_regs, &ipx_regs);
        }
        for (packet = 0; packet <= 15; ++packet) {
            unsigned *selector = ipx_payload_selectors + packet;

            ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
            ipx_regs.x.edx = *selector;
            int386(INT_DPMI, &ipx_regs, &ipx_regs);
        }
    }
    ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
    ipx_regs.x.edx = network_receive_selector;
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
    ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
    ipx_regs.x.edx = incoming_ring_selectors[0];
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
    ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
    ipx_regs.x.edx = incoming_ring_selectors[1];
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
    ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
    ipx_regs.x.edx = incoming_ring_selectors[2];
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
    ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
    ipx_regs.x.edx = incoming_ring_selectors[3];
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
    ipx_regs.x.eax = DPMI_FREE_DOS_MEMORY;
    ipx_regs.x.edx = outgoing_ring_selector;
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
}

void reset_all_serial_ports_unused(void)
{
    int i;
    unsigned port;

    port = 0x3f8;
    probe_uart(port);
    wait_bios_ticks(1);
    if (probe_uart(port)) {
        for (i = 0; i < 16; ++i)
            inp(port);
        outp(port + UART_IER, 0);
        outp(port + UART_LCR, 0x80);
        outp(port, 0x30);
        outp(port + UART_LCR, 3);
        outp(port + UART_MCR, 0);
    }
    port = 0x2f8;
    probe_uart(port);
    wait_bios_ticks(1);
    if (probe_uart(port)) {
        for (i = 0; i < 16; ++i)
            inp(port);
        outp(port + UART_IER, 0);
        outp(port + UART_LCR, 0x80);
        outp(port, 0x30);
        outp(port + UART_LCR, 3);
        outp(port + UART_MCR, 0);
    }
    port = 0x3e8;
    probe_uart(port);
    wait_bios_ticks(1);
    if (probe_uart(port)) {
        for (i = 0; i < 16; ++i)
            inp(port);
        outp(port + UART_IER, 0);
        outp(port + UART_LCR, 0x80);
        outp(port, 0x30);
        outp(port + UART_LCR, 3);
        outp(port + UART_MCR, 0);
    }
    port = 0x2e8;
    probe_uart(port);
    wait_bios_ticks(1);
    if (probe_uart(port)) {
        for (i = 0; i < 16; ++i)
            inp(port);
        outp(port + UART_IER, 0);
        outp(port + UART_LCR, 0x80);
        outp(port, 0x30);
        outp(port + UART_LCR, 3);
        outp(port + UART_MCR, 0);
    }
}

int probe_modem_echo(unsigned port)
{
    unsigned deadline, status;
    do { while (!(inp(port + UART_LSR) & 0x20)) { } outp(port, ('A')); } while (0);
    do { while (!(inp(port + UART_LSR) & 0x20)) { } outp(port, ('T')); } while (0);
    do { while (!(inp(port + UART_LSR) & 0x20)) { } outp(port, ('\r')); } while (0);
    deadline = *(volatile unsigned *)0x46c + 3;
    while (deadline > *(volatile unsigned *)0x46c) {
    }
    status = (inp(port + UART_LSR) & 0x9f) << 8;
    if (status & 0x100) {
        status |= inp(port) & 255;
    }
    if ((unsigned char)status == 'A' || (unsigned char)status == 'T'
        || (unsigned char)status == '\r') {
        return 1;
    }
    return 0;
}

int probe_modem_ok(unsigned port)
{
    unsigned deadline, status;
    do { while (!(inp(port + UART_LSR) & 0x20)) { } outp(port, ('A')); } while (0);
    do { while (!(inp(port + UART_LSR) & 0x20)) { } outp(port, ('T')); } while (0);
    do { while (!(inp(port + UART_LSR) & 0x20)) { } outp(port, ('\r')); } while (0);
    deadline = *(volatile unsigned *)0x46c + 3;
    while (deadline > *(volatile unsigned *)0x46c) {
    }
    status = (inp(port + UART_LSR) & 0x9f) << 8;
    if (status & 0x100) {
        status |= inp(port) & 255;
    }
    if ((unsigned char)status == 'O' || (unsigned char)status == 'K'
        || (unsigned char)status == '\n') {
        return 1;
    }
    return 0;
}

void detect_modem_echo_port_unused(void)
{
    probe_uart(0x3f8);
    wait_bios_ticks(1);
    if (probe_uart(0x3f8) && probe_modem_echo(0x3f8)) {
        network_serial_port = 0x3f8;
        network_serial_irq = 4;
        return;
    }
    probe_uart(0x2f8);
    wait_bios_ticks(1);
    if (probe_uart(0x2f8) && probe_modem_echo(0x2f8)) {
        network_serial_port = 0x2f8;
        network_serial_irq = 3;
        return;
    }
    probe_uart(0x3e8);
    wait_bios_ticks(1);
    if (probe_uart(0x3e8) && probe_modem_echo(0x3e8)) {
        network_serial_port = 0x3e8;
        network_serial_irq = 4;
        return;
    }
    probe_uart(0x2e8);
    wait_bios_ticks(1);
    if (probe_uart(0x2e8) && probe_modem_echo(0x2e8)) {
        network_serial_port = 0x2e8;
        network_serial_irq = 3;
    }
}

void detect_modem_ok_port_unused(void)
{
    probe_uart(0x3f8);
    wait_bios_ticks(1);
    if (probe_uart(0x3f8) && probe_modem_ok(0x3f8)) {
        network_serial_port = 0x3f8;
        network_serial_irq = 4;
        return;
    }
    probe_uart(0x2f8);
    wait_bios_ticks(1);
    if (probe_uart(0x2f8) && probe_modem_ok(0x2f8)) {
        network_serial_port = 0x2f8;
        network_serial_irq = 3;
        return;
    }
    probe_uart(0x3e8);
    wait_bios_ticks(1);
    if (probe_uart(0x3e8) && probe_modem_ok(0x3e8)) {
        network_serial_port = 0x3e8;
        network_serial_irq = 4;
        return;
    }
    probe_uart(0x2e8);
    wait_bios_ticks(1);
    if (probe_uart(0x2e8) && probe_modem_ok(0x2e8)) {
        network_serial_port = 0x2e8;
        network_serial_irq = 3;
    }
}

void disable_interrupts(void);
#pragma aux disable_interrupts = "cli";
void enable_interrupts(void);
#pragma aux enable_interrupts = "sti";

extern int uart_kind;
void serial_protected_isr(void);
void serial_real_mode_isr(void);

void initialize_uart(unsigned port, unsigned irq, unsigned baud)
{
    unsigned divisor;
    unsigned address;
    unsigned value;
    unsigned char vector;
    int index;
    int status;

    uart_port_base = port;
    divisor = 115200 / baud;
    ipx_regs.x.eax = DPMI_GET_PROT_INT_VECTOR;
    vector = irq + 8;
    ipx_regs.h.bl = vector;
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
    serial_saved_pm_selector = ipx_regs.x.ecx;
    serial_saved_pm_offset = ipx_regs.x.edx;
    ipx_regs.x.eax = DPMI_GET_REAL_INT_VECTOR;
    ipx_regs.h.bl = vector;
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
    serial_saved_rm_segment = ipx_regs.x.ecx;
    serial_saved_rm_offset = ipx_regs.x.edx;
    network_control_ring->write_index = 0;
    network_control_ring->read_index = 0;
    network_drain_ring->write_index = 0;
    network_drain_ring->read_index = 0;
    memset(network_control_ring->data, 0, 4096);
    memset(network_drain_ring->data, 0, 4096);
    outp(port + UART_IER, 0);
    outp(port + UART_LCR, 0x83);
    outp(port, divisor);
    outp(port + UART_IER, 0);
    outp(port + UART_LCR, 3);
    outp(port + UART_MCR, 0x0b);
    address = port;
    probe_uart(address);
    wait_bios_ticks(1);
    uart_kind = probe_uart(address);
    if (uart_kind == 0) {
        multiplayer_error = 104;
        return;
    }
    /* The FIFO size store is dead: the original keeps only the compare
       (cmp eax,4) and the following unconditional store. */
    if (uart_kind == 4)
        uart_transmit_fifo_size = 16;
    uart_transmit_fifo_size = 1;
    memcpy(serial_isr_code, &port, 2);
    value = ((unsigned)network_control_ring >> 4) & 0xffff;
    memcpy(serial_isr_code + 2, &value, 2);
    value = (unsigned)network_control_ring & 0xf;
    memcpy(serial_isr_code + 4, &value, 2);
    value = ((unsigned)network_drain_ring >> 4) & 0xffff;
    memcpy(serial_isr_code + 6, &value, 2);
    value = (unsigned)network_drain_ring & 0xf;
    memcpy(serial_isr_code + 8, &value, 2);
    value = uart_transmit_fifo_size;
    memcpy(serial_isr_code + 10, &value, 2);
    value = 1 << irq;
    memcpy(serial_isr_code + 12, &value, 2);
    value = (unsigned)serial_isr_code;
    value += 14;
    serial_isr_code = (unsigned char *)value;
    _fmemcpy(serial_isr_code, serial_real_mode_isr, 400);
    ipx_regs.x.eax = DPMI_SET_PROT_INT_VECTOR;
    ipx_regs.x.ebx = irq + 8;
    ipx_regs.x.ecx = FP_SEG(serial_protected_isr);
    ipx_regs.x.edx = FP_OFF(serial_protected_isr);
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
    ipx_regs.x.eax = DPMI_SET_REAL_INT_VECTOR;
    ipx_regs.x.ebx = irq + 8;
    ipx_regs.x.ecx = ((unsigned)serial_isr_code >> 4) & 0xffff;
    ipx_regs.x.edx = (unsigned)serial_isr_code & 0xf;
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
    if (uart_kind == 4)
        outp(network_serial_port + UART_FCR, 0xc7);
    else
        outp(network_serial_port + UART_FCR, 0);
    for (index = 0; index < 16; ++index)
        inp(network_serial_port);
    do {
        status = inp(network_serial_port + UART_IIR) & 7;
        switch (status) {
        case 0:
            inp(network_serial_port + UART_MSR);
            break;
        case 6:
            inp(network_serial_port + UART_LSR);
            break;
        case 2:
            break;
        case 4:
            inp(network_serial_port);
            break;
        }
    } while (!(status & 1));
    outp(PIC_DATA_PORT, inp(PIC_DATA_PORT) & ~(1 << irq));
    disable_interrupts();
    if (network_io_mode == 1)
        outp(port + UART_IER, 3);
    else
        outp(port + UART_IER, 0x0b);
    outp(PIC_COMMAND_PORT, 0xc2);
    enable_interrupts();
}

void shutdown_uart(unsigned port, unsigned irq)
{
    int i;
    outp(port + UART_IER, 0);
    outp(port + UART_MCR, 0);
    outp(port + UART_LCR, 0x83);
    outp(port, 0x30);
    outp(port + UART_LCR, 3);
    for (i = 0; i < 16; ++i)
        inp(port);
    outp(PIC_DATA_PORT, inp(PIC_DATA_PORT) | (1u << irq));
    ipx_regs.x.eax = DPMI_SET_REAL_INT_VECTOR;
    ipx_regs.x.ebx = irq + 8;
    ipx_regs.x.ecx = serial_saved_rm_segment;
    ipx_regs.x.edx = serial_saved_rm_offset;
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
    ipx_regs.x.eax = DPMI_SET_PROT_INT_VECTOR;
    ipx_regs.x.ebx = irq + 8;
    ipx_regs.x.ecx = serial_saved_pm_selector;
    ipx_regs.x.edx = serial_saved_pm_offset;
    int386(INT_DPMI, &ipx_regs, &ipx_regs);
}


int read_uart_status(unsigned port)
{
    int status = (inp(port + UART_LSR) & 0x9f) << 8;
    if (status & 0x100)
        inp(port);
    return status;
}

void write_uart_byte(unsigned port, unsigned char value)
{
    while (!(inp(port + UART_LSR) & 0x20)) {
    }
    outp(port, value);
}


void update_uart_control(unsigned port)
{
    if (network_io_mode == 1) {
        if (inp(port + UART_LSR) & 0x40) {
            outp(port + UART_IER, 3);
        }
    } else {
        if (inp(port + UART_LSR) & 0x40) {
            outp(port + UART_IER, 0x0b);
        }
    }
}

void send_modem_command(const char *command)
{
    unsigned i;

    for (i = 0; i < strlen(command); ++i) {
        while (!(inp(network_serial_port + UART_LSR) & 0x20)) {
        }
        outp(network_serial_port, command[i]);
    }
}

void reset_modem_response(void)
{
    strcpy(modem_response, "");
}

int match_modem_response(char *text)
{
    char received[2];

    received[1] = 0;
    reset_network_driver();
    while (network_receive_ring->write_index != network_receive_ring->read_index) {
        received[0] = network_receive_ring->data[network_receive_ring->read_index & 4095];
        strcat(modem_response, received);
        ++network_receive_ring->read_index;
    }
    return strstr(strupr(modem_response), strupr(text)) != 0;
}

unsigned swap_network_word(unsigned value)
{
    return ((value & 255) << 8) + ((value >> 8) & 255);
}

void simulate_ipx_interrupt(void)
{
    SIMULATE_IPX(&ipx_call_frame);
}

extern unsigned char ipx_frame_a[50];
extern unsigned char ipx_frame_b[50];

void simulate_ipx_frame_a(void)
{
    SIMULATE_IPX(&ipx_frame_a);
}

void simulate_ipx_frame_b(void)
{
    SIMULATE_IPX(&ipx_frame_b);
}



int detect_ipx_driver(void)
{
    memset(&ipx_segments, 0, sizeof(ipx_segments));
    memset(&ipx_regs, 0, sizeof(ipx_regs));
    ipx_segments.ds = ipx_segments.es = ipx_segments.fs = ipx_segments.gs =
        FP_SEG(&ipx_segments);
    ipx_regs.w.ax = DOS_IPX_INSTALL_CHECK;
    int386x(INT_DOS_MULTIPLEX, &ipx_regs, &ipx_regs, &ipx_segments);
    return ipx_regs.h.al == 0xff;
}

unsigned ipx_get_max_packet_size_unused(void)
{
    memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
    ipx_call_frame.ebx = 0x1a;
    SIMULATE_IPX(&ipx_call_frame);
    return ipx_call_frame.eax;
}

void ipx_relinquish_control_unused(void)
{
    memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
    ipx_call_frame.ebx = 0x0a;
    SIMULATE_IPX(&ipx_call_frame);
}

unsigned ipx_open_socket_unused(short socket)
{
    memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
    ipx_call_frame.edx = socket;
    ipx_call_frame.ebx = 0;
    SIMULATE_IPX(&ipx_call_frame);
    if (ipx_call_frame.eax == 0xfe)
        multiplayer_error = 102;
    return ipx_call_frame.edx;
}

void ipx_close_socket_unused(short socket)
{
    memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
    ipx_call_frame.edx = socket;
    ipx_call_frame.ebx = 1;
    SIMULATE_IPX(&ipx_call_frame);
}

void cancel_ipx_events(void)
{
    int packet;
    for (packet = 0; packet <= 15; ++packet) {
        memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
        ipx_call_frame.es = (FP_OFF(ipx_event_blocks[packet]) >> 4) & 0xffff;
        ipx_call_frame.ebx = 6;
        SIMULATE_IPX(&ipx_call_frame);
    }
}
void send_ipx_packet(void)
{
    memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
    ipx_call_frame.es = (FP_OFF(ipx_send_event) >> 4) & 0xffff;
    ipx_call_frame.ebx = 3;
    SIMULATE_IPX(&ipx_call_frame);
    if (ipx_call_frame.eax) {
        multiplayer_error = 0xca;
        return;
    }
    while (ipx_send_event->in_use == 0xff) {
        memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
        ipx_call_frame.ebx = 0x0a;
        SIMULATE_IPX(&ipx_call_frame);
    }
}
void listen_ipx_event(int packet)
{
    memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
    ipx_call_frame.es = (FP_OFF(ipx_event_blocks[packet]) >> 4) & 0xffff;
    ipx_call_frame.ebx = 4;
    SIMULATE_IPX(&ipx_call_frame);
    if (ipx_call_frame.eax)
        multiplayer_error = 0xcb;
}

extern void *ipx_local_address_ptr;

void get_ipx_internetwork_address(void)
{
    memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
    ipx_call_frame.es = (FP_OFF(ipx_local_address_ptr) >> 4) & 0xffff;
    ipx_call_frame.ebx = 9;
    SIMULATE_IPX(&ipx_call_frame);
}


int initialize_ipx_events(void)
{
    int packet;
    unsigned socket;
    struct IpxEventControlBlock __far *event;
    struct IpxPacketHeader __far *header;

    memset(&ipx_segments, 0, sizeof(ipx_segments));
    memset(&ipx_regs, 0, sizeof(ipx_regs));
    ipx_regs.w.ax = DOS_IPX_INSTALL_CHECK;
    int386x(INT_DOS_MULTIPLEX, &ipx_regs, &ipx_regs, &ipx_segments);
    if (ipx_regs.h.al != 0xff) {
        multiplayer_error = 101;
        return 0;
    }
    for (packet = 0; packet <= 15; ++packet) {
        ipx_event_blocks[packet]->in_use = 1;
        ipx_event_blocks[packet]->service_routine = 0;
        ipx_event_blocks[packet]->socket = swap_network_word(ipx_socket_offset + 0x5000 + network_port_latch);
        ipx_event_blocks[packet]->fragment_count = 2;
        ipx_event_blocks[packet]->fragments[0].address = ((FP_OFF(ipx_packets[packet]) >> 4) & 0xffff) << 16;
        ipx_event_blocks[packet]->fragments[0].size = sizeof(struct IpxPacketHeader);
        ipx_event_blocks[packet]->fragments[1].address = ((FP_OFF(ipx_payloads[packet]) >> 4) & 0xffff) << 16;
        ipx_event_blocks[packet]->fragments[1].size = 546;
    }
    fill_dwords((unsigned char *)FP_OFF(ipx_send_header) + 6, 0, 1);
    fill_words((unsigned char *)FP_OFF(ipx_send_header) + 10, 0xffff, 3);
    fill_words((unsigned char *)FP_OFF(ipx_send_event) + 28, 0xffff, 3);
    ipx_send_header->destination.socket = swap_network_word(ipx_socket_offset + 0x5000 + network_port_latch);
    socket = swap_network_word(ipx_socket_offset + 0x5000 + network_port_latch);
    event = ipx_send_event;
    event->socket = socket;
    event->service_routine = 0;
    header = ipx_send_header;
    header->type = 4;
    event->fragment_count = 2;
    event->fragments[0].address = ((FP_OFF(header) >> 4) & 0xffff) << 16;
    event->fragments[0].size = sizeof(struct IpxPacketHeader);
    event->fragments[1].address = ((FP_OFF(ipx_send_payload) >> 4) & 0xffff) << 16;
    event->fragments[1].size = 1;
    memset(&ipx_call_frame, 0, sizeof(ipx_call_frame));
    ipx_call_frame.ebx = 0x1a;
    simulate_ipx_interrupt();
    ipx_payload_limit = ipx_call_frame.eax - sizeof(struct IpxPacketHeader);
    return 1;
}

void reset_network_message_counter(int value, int port)
{
    unsigned char *packet;
    struct IpxEventControlBlock *event;

    if (++ipx_broadcast_counter > 34 || value == 0) {
        packet = ipx_broadcast_payload;
        packet[0] = 180;
        packet[1] = 181;
        packet[2] = (unsigned char)(port - 1);
        packet[3] = (unsigned char)value;
        packet[4] = 2;
        packet[5] = 182;
        packet[6] = 183;
        ipx_send_header->destination.socket = swap_network_word(ipx_socket_offset + 0x5000);
        event = ipx_broadcast_event;
        event->immediate_address[0] = 255;
        event->immediate_address[1] = 255;
        event->immediate_address[2] = 255;
        event->immediate_address[3] = 255;
        event->immediate_address[4] = 255;
        event->immediate_address[5] = 255;
        /* Reusing the consumed status keeps the original EBX allocation. */
        value = swap_network_word(ipx_socket_offset + 0x5000);
        event = ipx_broadcast_event;
        event->socket = value;
        event->service_routine = 0;
        event->fragment_count = 2;
        event->fragments[0].address = ((FP_OFF(ipx_send_header) >> 4) & 0xffff) << 16;
        event->fragments[0].size = sizeof(struct IpxPacketHeader);
        event->fragments[1].address = (((unsigned)ipx_broadcast_payload >> 4) & 0xffff) << 16;
        event->fragments[1].size = 7;
        memset(&ipx_broadcast_frame, 0, sizeof(ipx_broadcast_frame));
        ipx_broadcast_frame.es = ((unsigned)ipx_broadcast_event >> 4) & 0xffff;
        ipx_broadcast_frame.ebx = 3;
        SIMULATE_IPX(&ipx_broadcast_frame);
        ipx_send_header->destination.socket =
            swap_network_word(ipx_socket_offset + 0x5000 + network_port_latch);
        ipx_broadcast_counter = 0;
    }
}

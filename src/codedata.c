#ifdef CODE_DATA_MENU_SCX
unsigned char menu_scx_header[10] = {
    'R', 'I', 'X', '3', 0x80, 0x02, 0xe0, 0x01, 0xaf, 0x00
};
#elif defined(CODE_DATA_RACE_SCX)
unsigned char race_scx_headers[20] = {
    'R', 'I', 'X', '3', 0x40, 0x01, 0xc8, 0x00, 0xaf, 0x00,
    'R', 'I', 'X', '3', 0x40, 0x01, 0xc8, 0x00, 0xaf, 0x00
};
#elif defined(CODE_DATA_KBD_STATE)
const unsigned char keyboard_state_init[258] = { 0 };
#elif defined(CODE_DATA_MP_BANNER)
char multiplayer_engine_banner[] =
    "Multiplayer Engine v1.20 * Copyright (c) 1995-96 Kim Salo";
#elif defined(CODE_DATA_TIMER_STATE)
unsigned char timer_driver_state[70] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 3, 0, 0, 0, 0x8d, 0x40, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 0
};
#elif defined(CODE_DATA_SB_STATE)
unsigned char sb_driver_state[65] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0x8b, 0xc0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0x8d, 0x40, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0
};
#elif defined(CODE_DATA_DPMI_STATE)
extern void exception_stub_0(void);
extern void exception_stub_1(void);
extern void exception_stub_2(void);
extern void exception_stub_3(void);
extern void exception_stub_4(void);
extern void exception_stub_5(void);
extern void exception_stub_6(void);
extern void exception_stub_7(void);
extern void exception_stub_8(void);
extern void exception_stub_9(void);
extern void exception_stub_10(void);
extern void exception_stub_11(void);
extern void exception_stub_12(void);
extern void exception_stub_13(void);
extern void exception_stub_14(void);
extern void exception_stub_15(void);
extern void exception_stub_16(void);
extern void exception_stub_17(void);

#pragma pack(push, 1)
struct DpmiDriverData {
    unsigned short data_selector;
    unsigned char reserved_0[264];
    unsigned char irq_interrupts[16];
    unsigned char exc_flag;
    unsigned char pad_90;
    unsigned char saved_exc[144];
    void (*exc_stubs[18])(void);
    unsigned char saved_irqs[320];
    char exc_msg[165];
};
#pragma pack(pop)

struct DpmiDriverData dpmi_driver_data = {
    0x1234,
    { 0 },
    { 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
      0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77 },
    0,
    0x90,
    { 0 },
    {
        exception_stub_0, exception_stub_1, exception_stub_2,
        exception_stub_3, exception_stub_4, exception_stub_5,
        exception_stub_6, exception_stub_7, exception_stub_8,
        exception_stub_9, exception_stub_10, exception_stub_11,
        exception_stub_12, exception_stub_13, exception_stub_14,
        exception_stub_15, exception_stub_16, exception_stub_17
    },
    { 0 },
    "\r\n\r\n\r\nException occurred during execution: System may be unstable! Please reboot!\r\n"
    "---------------------------------------------------------------------------\r\n\r\n\x07$"
};
#endif

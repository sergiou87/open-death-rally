#include <stdarg.h>
#include <stdio.h>
#include "dpmi.h"
#include "drally.h"
#include "network.h"
#include <conio.h>
#include <string.h>
#include "soundcfg.h"


/* Use the original function, not the stream-access macro. */
#undef putchar


/* Preserve the emitted cleanup after the original exit calls. */
void exit(int code);
void set_error_text_mode(void);

#pragma aux set_error_text_mode = "mov eax,3" "int 10h" modify [eax];

void driver_fatal_error(int code, ...)
{
    char messages[] =
        "\001Unable to allocate sufficient amount of Base Memory!\0"
        "\002Unable to free Base Memory block!\0"
        "\003Unable to change the size of a Base Memory block!\0"
        "\004Unable to allocate sufficient amount of Flat Memory!\0"
        "\005Unable to free Flat Memory block!\0"
        "\006Unable to change the size Flat Memory block!\0"
        "\007Flat Memory block handle has changed while resizing!\0"
        "\010Selector Allocation failed! Not enough Selectors!\0"
        "\011Selector Deallocation failed!\0"
        "\012Unable to set Selector's Base!\0"
        "\013Unable to set Selector's Limit!\0"
        "\014...\0"
        "\015Unable to allocate sufficient amount of Heap Memory!\0"
        "\016Unable to free a Heap Memory block!\0"
        "\017Unable to change the size of a Heap Memory block!\0"
        "\020You need at least a standard VGA!\0"
        "\021Integrity Failure! File '%s' has been changed!\0"
        "\022File Error! Couldn't find Archive '%s'!\0"
        "\023File Error! Couldn't find File '%s'!\0"
        "\024File Error! Couldn't find File '%s' inside Archive '%s'!\0"
        "\025Unable to create Memory Log File '%s'!\0"
        "\026Unable to write to Memory Log File '%s'!\0"
        "\027Heap memory block size exceeded!\0"
        "\040SoundBlaster or compatible initialization failed!\0"
        "\041SoundBlaster or compatible I/O Error!\0"
        "\050Sound Module '%s' is invalid!\0"
        "\051Sound Module '%s' doesn't contain any data to play!\0"
        "\377";
    char *message = messages;
    va_list arguments;

    while (*message != 255 && *message != (unsigned char)code)
        while (*message++) {
        }
    shutdown_runtime();
    if (multiplayer_enabled)
        shutdown_multiplayer();
    set_error_text_mode();
    if (*message == 255) {
        printf("\nESP Fatal Error 255:\n--------------------\nUndefined Fatal Error %d!\n\a",
               (unsigned char)code);
        exit(255);
    }
    ++message;
    va_start(arguments, code);
    printf("\nESP Fatal Error %d:\n--------------------\n", (unsigned char)code);
    while (*message) {
        if (*message == '%') {
            ++message;
            switch (*message) {
            case 'd':
                printf("%d", va_arg(arguments, int));
                break;
            case 's':
                printf("%s", va_arg(arguments, char *));
                break;
            default:
                putchar(*message);
                break;
            }
        } else {
            putchar(*message);
        }
        ++message;
    }
    printf("\n\a");
    printf("Please consult DRHELP.EXE for more information on how to resolve this problem.\n");
    va_end(arguments);
    exit((unsigned char)code);
}



void wait_for_tick(void)
{
    unsigned tick = timer_get_ticks();

    while (tick == timer_get_ticks()) {
    }
}


void print_console_string(const char *text)
{
    int index;

    for (index = 0; index < (int)strlen(text); ++index)
        putch(text[index]);
}



/* IDA split this function; the inventory only knows its tail at 0x56DA0
   (FLIRT misnamed it __full_io_exit). The real code is the switch table at
   0x56CC0 followed by the function at 0x56CD8..0x57043, so it is registered
   as a whole source module. CONST pieces: [0,328)->0x114CC4, [328,332)->
   0x114C68 (the "%d" shared with driver_fatal_error's pool, same original
   unit), [332,1004)->0x114E0C.

   Sound setup at startup: use the detected configuration, or with /s ask the
   player for card, port, IRQ and DMA. The scanf calls store a full int into
   the byte-sized card, IRQ and DMA locals, as the original does. */
void select_sound_configuration(void)
{
    unsigned short port;
    unsigned char irq;
    unsigned char dma;
    unsigned char card;

    detect_sound_configuration(&card, &port, &irq, &dma);
    if (card == 1)
        card = 0;
    if (!find_argument("/s")) {
        if (card == 0x20)
            printf("Detected Gravis UltraSound\n");
        if (card != 0x20)
            printf("card=%d\n", card);
        if (card != 0x20)
            printf("port=%x\n", (unsigned short)port);
        if (card != 0x20)
            printf("irq=%d\n", irq);
        if (card != 0x20)
            printf("dma=%d\n", dma);
    } else {
        printf("-----------------------------\n");
        printf("SELECT SOUND CARD         \n");
        printf("   0 = No sound card          \n");
        printf("   1 = Gravis UltraSound      \n");
        printf("   2 = Sound Blaster (mono)   \n");
        printf("   3 = Sound Blaster Pro      \n");
        printf("   4 = Sound Blaster 16       \n");
        printf("   5 = SB Compatible          \n");
        printf("> ");
        scanf("%d", &card);
        if (card == 1)
            card = 0x20;
        if (card == 2)
            card = 0x11;
        if (card == 3)
            card = 0x12;
        if (card == 4)
            card = 0x13;
        if (card == 5)
            card = 0x18;
        if (card != 0) {
            printf("-----------------------------\n");
            printf("SELECT PORT:               \n");
            printf("   1 = 210h                   \n");
            printf("   2 = 220h                   \n");
            printf("   3 = 230h                   \n");
            printf("   4 = 240h                   \n");
            printf("   5 = 250h                   \n");
            printf("   6 = 260h                   \n");
            printf("> ");
            scanf("%d", &port);
            port = port * 16 + 0x200;
            printf("-----------------------------\n");
            printf("SELECT IRQ:                \n");
            printf("   1 = 2                      \n");
            printf("   2 = 3                      \n");
            printf("   3 = 5                      \n");
            printf("   4 = 7                      \n");
            printf("   5 = 11                     \n");
            printf("   6 = 15                     \n");
            printf("> ");
            scanf("%d", &irq);
            switch (irq) {
            /* Separate identical bodies, merged after register allocation:
               writing "case 1: case 2:" moves the card temporary from BH
               to BL. */
            case 1:
                irq = 2;
                break;
            case 2:
                irq = 2;
                break;
            case 3:
                irq = 5;
                break;
            case 4:
                irq = 7;
                break;
            case 5:
                irq = 11;
                break;
            case 6:
                irq = 15;
                break;
            }
            printf("-----------------------------\n");
            printf("SELECT DMA:                \n");
            printf("   0 = 0                      \n");
            printf("   1 = 1                      \n");
            printf("   3 = 3                      \n");
            printf("> ");
            scanf("%d", &dma);
        }
    }
    configure_sound(card, port, irq, dma);
}

void close_sound_driver(void);

void shutdown_sound_and_runtime(void)
{
    close_sound_driver();
    shutdown_runtime();
}

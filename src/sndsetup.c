#include <stdio.h>

#include "drally.h"
#include "soundcfg.h"

/* The original passes byte and word locals to scanf("%d"); each sits in its
   own four-byte stack slot, so the full-int store is harmless. The module is
   still unregistered: the card printout caches the device byte in BL where
   the original uses BH (3 bytes). */
void setup_game_sound(void)
{
    unsigned char irq;
    unsigned short port;
    unsigned char device;
    unsigned char dma;

    detect_sound_configuration(&device, &port, &irq, &dma);
    if (device == 1)
        device = 0;
    if (!find_argument("/s")) {
        if (device == 0x20)
            printf("Detected Gravis UltraSound\n");
        if (device != 0x20)
            printf("card=%d\n", device);
        if (device != 0x20)
            printf("port=%x\n", port);
        if (device != 0x20)
            printf("irq=%d\n", irq);
        if (device != 0x20)
            printf("dma=%d\n", dma);
    } else {
        printf(sound_card_menu_separator);
        printf(sound_card_menu_heading);
        printf(sound_card_menu_choices[0]);
        printf(sound_card_menu_choices[1]);
        printf(sound_card_menu_choices[2]);
        printf(sound_card_menu_choices[3]);
        printf(sound_card_menu_choices[4]);
        printf(sound_card_menu_choices[5]);
        printf(sound_setup_choice_prompt);
        scanf("%d", &device);
        if (device == 1)
            device = 0x20;
        if (device == 2)
            device = 0x11;
        if (device == 3)
            device = 0x12;
        if (device == 4)
            device = 0x13;
        if (device == 5)
            device = 0x18;
        if (device) {
            printf(sound_port_menu_separator);
            printf(sound_port_menu_heading);
            printf(sound_port_menu_choices[0]);
            printf(sound_port_menu_choices[1]);
            printf(sound_port_menu_choices[2]);
            printf(sound_port_menu_choices[3]);
            printf(sound_port_menu_choices[4]);
            printf(sound_port_menu_choices[5]);
            printf(sound_setup_choice_prompt);
            scanf("%d", &port);
            port = (port << 4) + 0x200;
            printf(sound_irq_menu_separator);
            printf(sound_irq_menu_heading);
            printf(sound_irq_menu_choices[0]);
            printf(sound_irq_menu_choices[1]);
            printf(sound_irq_menu_choices[2]);
            printf(sound_irq_menu_choices[3]);
            printf(sound_irq_menu_choices[4]);
            printf(sound_irq_menu_choices[5]);
            printf(sound_setup_choice_prompt);
            scanf("%d", &irq);
            switch (irq) {
            case 1:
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
            printf(sound_dma_menu_separator);
            printf(sound_dma_menu_heading);
            printf(sound_dma_menu_choices[0]);
            printf(sound_dma_menu_choices[1]);
            printf(sound_dma_menu_choices[2]);
            printf(sound_setup_choice_prompt);
            scanf("%d", &dma);
        }
    }
    configure_sound(device, port, irq, dma);
}

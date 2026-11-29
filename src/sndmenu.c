#include "soundcfg.h"

char sound_card_menu_separator[] = "-----------------------------\n";
char sound_card_menu_heading[] = "SELECT SOUND CARD         \n";
char sound_card_menu_choices[6][32] = {
    "   0 = No sound card          \n",
    "   1 = Gravis UltraSound      \n",
    "   2 = Sound Blaster (mono)   \n",
    "   3 = Sound Blaster Pro      \n",
    "   4 = Sound Blaster 16       \n",
    "   5 = SB Compatible          \n"
};
char sound_setup_choice_prompt[] = "> ";

char sound_port_menu_separator[] = "-----------------------------\n";
char sound_port_menu_heading[] = "SELECT PORT:               \n";
char sound_port_menu_choices[6][32] = {
    "   1 = 210h                   \n",
    "   2 = 220h                   \n",
    "   3 = 230h                   \n",
    "   4 = 240h                   \n",
    "   5 = 250h                   \n",
    "   6 = 260h                   \n"
};

char sound_irq_menu_separator[] = "-----------------------------\n";
char sound_irq_menu_heading[] = "SELECT IRQ:                \n";
char sound_irq_menu_choices[6][32] = {
    "   1 = 2                      \n",
    "   2 = 3                      \n",
    "   3 = 5                      \n",
    "   4 = 7                      \n",
    "   5 = 11                     \n",
    "   6 = 15                     \n"
};

char sound_dma_menu_separator[] = "-----------------------------\n";
char sound_dma_menu_heading[] = "SELECT DMA:                \n";
char sound_dma_menu_choices[3][32] = {
    "   0 = 0                      \n",
    "   1 = 1                      \n",
    "   3 = 3                      \n"
};

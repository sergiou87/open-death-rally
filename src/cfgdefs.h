#ifndef CFGDEFS_H
#define CFGDEFS_H

struct DefaultLapRecord {
    char name[12];
    int minutes, seconds, hundredths;
};

struct DefaultOpponent {
    char name[12];
    int races, difficulty;
};

extern struct DefaultLapRecord default_lap_records[6][18];
extern struct DefaultOpponent default_opponents[10];
extern int selected_com_port, modem_tone_dialing, game_launch_count;
extern int music_volume, network_serial_irq;
extern char modem_initial_string[];

void initialize_default_configuration(void);

extern unsigned char configuration_sound_device;
extern unsigned char configuration_sound_irq, configuration_sound_dma;
extern unsigned configuration_sound_port;
#define configuration_serial_port (menu_layouts[7].selection)
void load_configuration(void);

#endif

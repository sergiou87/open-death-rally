#ifndef PALETTE_H
#define PALETTE_H

struct PaletteRgb {
    unsigned char red, green, blue;
};

extern unsigned char race_palette[768];
extern int normalized_race_palette[256][3];
extern int normalized_menu_palette[256][3];
extern int backup_menu_palette[256][3];
extern unsigned race_palette_fade_step;
extern int menu_palette_ticks;
extern int menu_palette_selection;

void prepare_race_palette(void);
void normalize_race_palette(void);
void apply_menu_palette(void);
void load_default_menu_palette(void);
void fade_race_palette_out_step(void);
void fade_race_palette_in_step(void);
void pulse_shop_palette(void);
void prepare_profile_menu_palette(void);
void fade_screen_and_audio_out(void);
void fade_race_screen_and_audio_out(void);
void build_shop_palette_ramp(float red, float green, float blue);
void build_menu_color_ramp(float red, float green, float blue);
void build_menu_palette_ramp(float red, float green, float blue);
void tick_menu_palette(void);

void build_result_palette_ramp(int color, float red, float green, float blue);

#endif

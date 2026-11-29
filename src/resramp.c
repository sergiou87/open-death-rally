#include "drally.h"
#include "palette.h"
#include "fixed.h"

void build_result_palette_ramp(int color, float red, float green, float blue)
{
    float light_green_step;
    float dark_blue_step;
    float dark_green_step;
    float light_blue_step;
    float dark_red_step;
    int dark;
    int light;
    float light_red_step;
    int red_value;
    int green_value;
    int blue_value;

    dark_red_step = (red - red / 10.0) / 8.0;
    dark_green_step = (green - green / 10.0) / 8.0;
    dark_blue_step = (blue - blue / 10.0) / 8.0;
    for (dark = 0; dark < 8; ++dark) {
        red_value = red / 10.0 + dark * dark_red_step;
        green_value = green / 10.0 + dark * dark_green_step;
        blue_value = blue / 10.0 + dark * dark_blue_step;
        normalized_menu_palette[color][0] = fixed_divide((unsigned)red_value << 16, 100 << 16);
        normalized_menu_palette[color][1] = fixed_divide((unsigned)green_value << 16, 100 << 16);
        normalized_menu_palette[color][2] = fixed_divide((unsigned)blue_value << 16, 100 << 16);
        ++color;
    }

    light_red_step = (63.0f - red) / 8.0f;
    light_green_step = (63.0f - green) / 8.0f;
    light_blue_step = (63.0f - blue) / 8.0f;
    for (light = 0; light < 8; ++light) {
        red_value = red + light * light_red_step;
        green_value = green + light * light_green_step;
        blue_value = blue + light * light_blue_step;
        normalized_menu_palette[color][0] = fixed_divide((unsigned)red_value << 16, 100 << 16);
        normalized_menu_palette[color][1] = fixed_divide((unsigned)green_value << 16, 100 << 16);
        normalized_menu_palette[color][2] = fixed_divide((unsigned)blue_value << 16, 100 << 16);
        ++color;
    }
}

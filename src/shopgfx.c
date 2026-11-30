#include "drally.h"
#include "assets.h"
#include "glyphs.h"
#include "profile.h"
#include <string.h>

extern unsigned char half_font_widths[];


void load_shop_graphics(void)
{
    shop_pulse_brightness = 100;
    shop_pulse_dir = 0;
    shop_continue_frame = 0;
    shop_armor_anim_dir = 0;
    shop_armor_frame = 0;
    shop_tire_frame = 0;
    shop_engine_frame = 0;
    shop_car_frame = 0;
    shop_selected_panel = 5;
    if (player_profiles[current_profile].car_model < 5) {
        shop_selected_car = player_profiles[current_profile].car_model + 1;
    } else {
        shop_selected_car = 5;
    }
    menu_transition_buffer = menu_saved_screen = allocate_memory(0x4b000);
    event_dealer_portrait = allocate_memory(0x3400);
    event_sponsor_portrait = allocate_memory(0x3400);
    event_sabotage_portrait = allocate_memory(0x3400);
    event_reaper_portrait = allocate_memory(0x3400);
    status_panel_base = allocate_memory(0x5400);
    status_pip_graphic = allocate_memory(0x4b0);
    small_font_shop = allocate_memory(0x8f0);
    shop_selector_frame = allocate_memory(0x900);
    shop_arrows_graphic = allocate_memory(0x1000);
    upgrade_max_graphic = allocate_memory(0x12000);
    shop_item_graphics[14] = allocate_memory(0x1af00);
    shop_item_graphics[15] = allocate_memory(0x1a77b);
    shop_item_graphics[16] = allocate_memory(0x18f14);
    shop_item_graphics[17] = allocate_memory(0x18f51);
    shop_item_graphics[18] = allocate_memory(0x1a060);
    shop_item_graphics[19] = allocate_memory(0x1bea2);
    shop_item_graphics[0] = allocate_memory(0x1800);
    shop_item_graphics[1] = allocate_memory(0x1800);
    shop_item_graphics[2] = allocate_memory(0x1800);
    shop_item_graphics[3] = allocate_memory(0x1800);
    shop_item_graphics[4] = allocate_memory(0x1800);
    shop_item_graphics[5] = allocate_memory(0x1800);
    shop_item_graphics[10] = allocate_memory(0xa235);
    shop_item_graphics[11] = allocate_memory(0xae36);
    shop_item_graphics[12] = allocate_memory(0xb413);
    shop_item_graphics[13] = allocate_memory(0xd788);
    shop_item_graphics[6] = allocate_memory(0x511c);
    shop_item_graphics[7] = allocate_memory(0x52b8);
    shop_item_graphics[8] = allocate_memory(0x5724);
    shop_item_graphics[9] = allocate_memory(0x5f1e);
    shop_item_graphics[20] = allocate_memory(0x5ffb);
    shop_item_graphics[21] = allocate_memory(0x6dd9);
    shop_item_graphics[22] = allocate_memory(0x7922);
    shop_item_graphics[23] = allocate_memory(0x7801);
    repair_anim_graphic = allocate_memory(0x878b);
    continue_anim_graphic = allocate_memory(0x8ae9);
    shop_frame_scratch = allocate_memory(0x1800);
    volume_cursor_graphic = allocate_memory(0xf0);
    slider_cursor_graphic = allocate_memory(0xf0);
    color_slider_graphic = allocate_memory(0x1260);
    music_slider_graphic = allocate_memory(0x1020);
    car_name_graphics = allocate_memory(0x2400);
    car_slot_base = allocate_memory(0x2400);
    engine_slot_base = allocate_memory(0x2400);
    tire_slot_base = allocate_memory(0x2400);
    armor_slot_base = allocate_memory(0x2400);
    repair_slot_base = allocate_memory(0x2400);
    continue_slot_base = allocate_memory(0x2400);
    market_items_graphic = allocate_memory(0x1b000);
    market_dealer_graphic = allocate_memory(0x2400);
    market_header_active = allocate_memory(0x2800);
    market_header_inactive = allocate_memory(0x2800);
    bpa_read("MENU.BPA", archive_scratch, "statbas7.bpk");
    bpk_decode(status_panel_base, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "statpop4.bpk");
    bpk_decode(status_pip_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "f-sma3f.bpk");
    bpk_decode(small_font_shop, archive_scratch);
    bpa_read("MENU.BPA", shop_item_graphics[14], "kupla.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[15], "pickup.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[16], "sedan.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[17], "camaro.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[18], "porsche.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[19], "lotus.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[10], "engi1.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[11], "engi2.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[12], "engi3.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[13], "engi4.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[6], "tire1.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[7], "tire2.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[8], "tire3.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[9], "tire4.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[20], "armor1.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[21], "armor2.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[22], "armor3.bpk");
    bpa_read("MENU.BPA", shop_item_graphics[23], "armor4.bpk");
    bpa_read("MENU.BPA", continue_anim_graphic, "contani.bpk");
    bpa_read("MENU.BPA", repair_anim_graphic, "repaani.bpk");
    bpa_read("MENU.BPA", archive_scratch, "carbas2.bpk");
    bpk_decode(car_slot_base, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "spons1b.bpk");
    bpk_decode(event_sponsor_portrait, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "drugdeal.bpk");
    bpk_decode(event_dealer_portrait, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "event_2.bpk");
    bpk_decode(event_sabotage_portrait, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "reaper_x.bpk");
    bpk_decode(event_reaper_portrait, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "blacktx1.bpk");
    bpk_decode(market_header_active, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "blacktx2.bpk");
    bpk_decode(market_header_inactive, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "dealer2b.bpk");
    bpk_decode(market_dealer_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "market1e.bpk");
    bpk_decode(market_items_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "bases4.bpk");
    bpk_decode_slice(0x2400, 0, engine_slot_base, archive_scratch);
    bpk_decode_slice(0x2400, 0x2400, tire_slot_base, archive_scratch);
    bpk_decode_slice(0x2400, 0x4800, armor_slot_base, archive_scratch);
    bpk_decode_slice(0x2400, 0x6c00, repair_slot_base, archive_scratch);
    bpk_decode_slice(0x2400, 0x9000, continue_slot_base, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "scenecar.bpk");
    bpk_decode_slice(0x1800, 0, shop_item_graphics[0], archive_scratch);
    bpk_decode_slice(0x1800, 0x1800, shop_item_graphics[1], archive_scratch);
    bpk_decode_slice(0x1800, 0x3000, shop_item_graphics[2], archive_scratch);
    bpk_decode_slice(0x1800, 0x4800, shop_item_graphics[3], archive_scratch);
    bpk_decode_slice(0x1800, 0x6000, shop_item_graphics[4], archive_scratch);
    bpk_decode_slice(0x1800, 0x7800, shop_item_graphics[5], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "choo2.bpk");
    bpk_decode(shop_selector_frame, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "arrows1d.bpk");
    bpk_decode(shop_arrows_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "maxi1f.bpk");
    bpk_decode(upgrade_max_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "carname.bpk");
    bpk_decode(car_name_graphics, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "slidmus2.bpk");
    bpk_decode(music_slider_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "slidcur3.bpk");
    bpk_decode(slider_cursor_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "volcur2.bpk");
    bpk_decode(volume_cursor_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "slidcop2.bpk");
    bpk_decode(color_slider_graphic, archive_scratch);
}

void release_game_buffers(void)
{
    free_memory(menu_saved_screen);
    free_memory(status_panel_base);
    free_memory(status_pip_graphic);
    free_memory(small_font_shop);
    free_memory(shop_selector_frame);
    free_memory(shop_arrows_graphic);
    free_memory(upgrade_max_graphic);
    free_memory(shop_item_graphics[0]);
    free_memory(shop_item_graphics[1]);
    free_memory(shop_item_graphics[2]);
    free_memory(shop_item_graphics[3]);
    free_memory(shop_item_graphics[4]);
    free_memory(shop_item_graphics[5]);
    free_memory(shop_item_graphics[14]);
    free_memory(shop_item_graphics[15]);
    free_memory(shop_item_graphics[16]);
    free_memory(shop_item_graphics[17]);
    free_memory(shop_item_graphics[18]);
    free_memory(shop_item_graphics[19]);
    free_memory(shop_item_graphics[10]);
    free_memory(shop_item_graphics[11]);
    free_memory(shop_item_graphics[12]);
    free_memory(shop_item_graphics[13]);
    free_memory(shop_item_graphics[6]);
    free_memory(shop_item_graphics[7]);
    free_memory(shop_item_graphics[8]);
    free_memory(shop_item_graphics[9]);
    free_memory(shop_item_graphics[20]);
    free_memory(shop_item_graphics[21]);
    free_memory(shop_item_graphics[22]);
    free_memory(shop_item_graphics[23]);
    free_memory(repair_anim_graphic);
    free_memory(continue_anim_graphic);
    free_memory(shop_frame_scratch);
    free_memory(event_dealer_portrait);
    free_memory(event_sponsor_portrait);
    free_memory(event_sabotage_portrait);
    free_memory(event_reaper_portrait);
    free_memory(volume_cursor_graphic);
    free_memory(slider_cursor_graphic);
    free_memory(color_slider_graphic);
    free_memory(music_slider_graphic);
    free_memory(car_name_graphics);
    free_memory(car_slot_base);
    free_memory(engine_slot_base);
    free_memory(tire_slot_base);
    free_memory(armor_slot_base);
    free_memory(repair_slot_base);
    free_memory(continue_slot_base);
    free_memory(market_items_graphic);
    free_memory(market_dealer_graphic);
    free_memory(market_header_active);
    free_memory(market_header_inactive);
}

int measure_centered_small_text(const char *text)
{
    int index = 0;
    int width = 0;
    for (; index < (int)strlen(text); (++index)) {
        {
            width += (unsigned char)notice_font_widths[(unsigned char)(text[index]) - 30];
        }
    }
    return (96 - width) / 2;
}

int measure_help_text(const char *text)
{
    int index = 0;
    int width = 0;

    for (; index < (int)strlen(text); ++index) {
        unsigned char ch = (unsigned char)text[index];
        if (ch >= GLYPH_TOKEN_BASE && ch <= GLYPH_TOKEN_MAX)
            width += 15;
        else
            width += (unsigned char)notice_font_widths[ch - 30];
    }
    return width;
}

int measure_centered_dollar_text(const char *text)
{
    int index = 0;
    int width = 0;
    const char *cursor = text;

    for (; index < (int)strlen(text); ++index, ++cursor) {
        if (*cursor == '$')
            width += numeric_font_metrics.advances[0];
        else
            width += numeric_font_metrics.advances[(unsigned char)*cursor - '/'];
    }
    return (96 - width) / 2;
}

int center_market_price(const char *text)
{
    return measure_centered_dollar_text(text);
}

int measure_notice_text(const char *text)
{
    int index = 0;
    int width = 0;

    for (; index < (int)strlen(text); ++index)
        width += (unsigned char)record_font_widths[(unsigned char)text[index] - 30];
    return width;
}

int measure_centered_notice_text(const char *text)
{
    int index = 0;
    int width = 0;

    for (; index < (int)strlen(text); ++index)
        width += (unsigned char)record_font_widths[(unsigned char)text[index] - 30];
    return (96 - width) / 2;
}

int center_notice_text(const char *text)
{
    return measure_centered_small_text(text);
}

int measure_centered_menu_text(const char *text)
{
    int index = 0;
    int width = 0;
    const char *cursor = text;

    for (; index < (int)strlen(text); ++cursor, ++index)
        width += (unsigned char)help_font_widths[(unsigned char)*cursor - 30];
    return (96 - width) / 2;
}

int center_record_text(const char *text)
{
    return measure_centered_notice_text(text);
}

int measure_half_font_text(const char *text)
{
    int index = 0;
    int width = 0;

    for (; index < (int)strlen(text); ++index)
        width += (unsigned char)help_font_widths[(unsigned char)text[index] - 30];
    return width / 2;
}

int measure_half_text(const char *text)
{
    return measure_half_font_text(text);
}

int measure_record_text(const char *text)
{
    return measure_notice_text(text);
}

int measure_text_rank(const char *text)
{
    return measure_notice_text(text);
}

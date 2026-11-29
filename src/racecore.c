#include <graph.h>
#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include "pcx.h"
#include "racerun.h"
#include <string.h>
#include "drally.h"
#include "race.h"
#include "network.h"
#include "particle.h"
#include "blit.h"
#include "raceblit.h"
#include "soundcfg.h"
#include "palette.h"
#include "controls.h"
#include "assets.h"


extern unsigned char *particle_background;
unsigned char gen_u1(void);
#pragma aux gen_u1 = "" value [cl] modify exact [cl];
void use_u1(unsigned char x);
#pragma aux use_u1 = "" parm nomemory [cl] modify exact [cl];
int hold_ebx(void);
#pragma aux hold_ebx = "" parm nomemory [] value [ebx] modify nomemory exact [];
void drop_ebx(int v);
#pragma aux drop_ebx = "" parm nomemory [ebx] modify nomemory exact [];

#ifdef __WATCOMC__
void copy_small_glyph(unsigned char *destination, const unsigned char *source,
                       unsigned width, unsigned height);
#pragma aux copy_small_glyph = \
    "row:" \
    "mov ch,dl" \
    "column:" \
    "mov al,[esi]" \
    "or al,al" \
    "jz transparent" \
    "mov [edi],al" \
    "transparent:" \
    "inc edi" \
    "inc esi" \
    "dec ch" \
    "jnz column" \
    "add edi,320" \
    "sub edi,edx" \
    "dec cl" \
    "jnz row" \
    parm [edi] [esi] [edx] [ecx] modify [eax ecx esi edi];
#else
static void copy_small_glyph(unsigned char *destination, const unsigned char *source,
                             unsigned width, unsigned height)
{
    unsigned char rows = (unsigned char)height;
    do {
        unsigned char cols = (unsigned char)width;
        do {
            unsigned char pixel = *source++;
            if (pixel != 0)
                *destination = pixel;
            destination++;
        } while (--cols != 0);
        destination = destination + 320 - width;
    } while (--rows != 0);
}
#endif
void draw_small_menu_text(unsigned char *buffer, const char *text)
{
    int index = 0;
    unsigned char *destination;
    int glyph;
    const char *current = text;
    for (; index < strlen(text); ++index) {
        glyph = *current;
        glyph = (glyph - 32) * 36 + (int)small_font_graphics;
        destination = buffer;
        copy_small_glyph(destination, (const unsigned char *)glyph, 6, 6);
        ++current;
        buffer += 6;
    }
}
void show_race_key_definitions(void)
{
    char text[60];
    int i, total, offset;
    strcpy(race_joystick_names[joystick_cancel_action], ".........NONE");
    strcpy(race_joystick_names[joystick_actions[0]], ".........LEFT");
    strcpy(race_joystick_names[joystick_actions[1]], "........RIGHT");
    strcpy(race_joystick_names[joystick_actions[2]], "...........UP");
    strcpy(race_joystick_names[joystick_actions[3]], ".........DOWN");
    strcpy(race_joystick_names[joystick_actions[4]], ".....BUTTON 1");
    strcpy(race_joystick_names[joystick_actions[5]], ".....BUTTON 2");
    strcpy(race_joystick_names[joystick_actions[6]], ".....BUTTON 3");
    strcpy(race_joystick_names[joystick_actions[7]], ".....BUTTON 4");
    strcpy(race_keyboard_names[1], "..........ESC");
    strcpy(race_keyboard_names[2], "............1");
    strcpy(race_keyboard_names[3], "............2");
    strcpy(race_keyboard_names[4], "............3");
    strcpy(race_keyboard_names[5], "............4");
    strcpy(race_keyboard_names[6], "............5");
    strcpy(race_keyboard_names[7], "............6");
    strcpy(race_keyboard_names[8], "............7");
    strcpy(race_keyboard_names[9], "............8");
    strcpy(race_keyboard_names[10], "............9");
    strcpy(race_keyboard_names[11], "............0");
    strcpy(race_keyboard_names[12], "........MINUS");
    strcpy(race_keyboard_names[13], "........EQUAL");
    strcpy(race_keyboard_names[14], "....BACKSPACE");
    strcpy(race_keyboard_names[15], "..........TAB");
    strcpy(race_keyboard_names[16], "............Q");
    strcpy(race_keyboard_names[17], "............W");
    strcpy(race_keyboard_names[18], "............E");
    strcpy(race_keyboard_names[19], "............R");
    strcpy(race_keyboard_names[20], "............T");
    strcpy(race_keyboard_names[21], "............Y");
    strcpy(race_keyboard_names[22], "............U");
    strcpy(race_keyboard_names[23], "............I");
    strcpy(race_keyboard_names[24], "............O");
    strcpy(race_keyboard_names[25], "............P");
    strcpy(race_keyboard_names[26], ".LEFT BRACKET");
    strcpy(race_keyboard_names[27], "RIGHT BRACKET");
    strcpy(race_keyboard_names[28], "........ENTER");
    strcpy(race_keyboard_names[29], ".LEFT CONTROL");
    strcpy(race_keyboard_names[30], "............A");
    strcpy(race_keyboard_names[31], "............S");
    strcpy(race_keyboard_names[32], "............D");
    strcpy(race_keyboard_names[33], "............F");
    strcpy(race_keyboard_names[34], "............G");
    strcpy(race_keyboard_names[35], "............H");
    strcpy(race_keyboard_names[36], "............J");
    strcpy(race_keyboard_names[37], "............K");
    strcpy(race_keyboard_names[38], "............L");
    strcpy(race_keyboard_names[39], "....SEMICOLON");
    strcpy(race_keyboard_names[40], ".........TICK");
    strcpy(race_keyboard_names[41], "...APOSTROPHE");
    strcpy(race_keyboard_names[42], "...LEFT SHIFT");
    strcpy(race_keyboard_names[43], "....BACKSLASH");
    strcpy(race_keyboard_names[44], "............Z");
    strcpy(race_keyboard_names[45], "............X");
    strcpy(race_keyboard_names[46], "............C");
    strcpy(race_keyboard_names[47], "............V");
    strcpy(race_keyboard_names[48], "............B");
    strcpy(race_keyboard_names[49], "............N");
    strcpy(race_keyboard_names[50], "............M");
    strcpy(race_keyboard_names[51], "........COMMA");
    strcpy(race_keyboard_names[52], ".......PERIOD");
    strcpy(race_keyboard_names[53], "........SLASH");
    strcpy(race_keyboard_names[54], "..RIGHT SHIFT");
    strcpy(race_keyboard_names[55], "..KEYPAD-STAR");
    strcpy(race_keyboard_names[56], ".....LEFT ALT");
    strcpy(race_keyboard_names[57], "........SPACE");
    strcpy(race_keyboard_names[58], ".....CAPSLOCK");
    strcpy(race_keyboard_names[59], "...........F1");
    strcpy(race_keyboard_names[60], "...........F2");
    strcpy(race_keyboard_names[61], "...........F3");
    strcpy(race_keyboard_names[62], "...........F4");
    strcpy(race_keyboard_names[63], "...........F5");
    strcpy(race_keyboard_names[64], "...........F6");
    strcpy(race_keyboard_names[65], "...........F7");
    strcpy(race_keyboard_names[66], "...........F8");
    strcpy(race_keyboard_names[67], "...........F9");
    strcpy(race_keyboard_names[68], "..........F10");
    strcpy(race_keyboard_names[69], "......NUMLOCK");
    strcpy(race_keyboard_names[70], "...SCROLLLOCK");
    strcpy(race_keyboard_names[71], ".....KEYPAD-7");
    strcpy(race_keyboard_names[72], ".....KEYPAD-8");
    strcpy(race_keyboard_names[73], ".....KEYPAD-9");
    strcpy(race_keyboard_names[74], ".KEYPAD-MINUS");
    strcpy(race_keyboard_names[75], ".....KEYPAD-4");
    strcpy(race_keyboard_names[76], ".....KEYPAD-5");
    strcpy(race_keyboard_names[77], ".....KEYPAD-6");
    strcpy(race_keyboard_names[78], "..KEYPAD-PLUS");
    strcpy(race_keyboard_names[79], ".....KEYPAD-1");
    strcpy(race_keyboard_names[80], ".....KEYPAD-2");
    strcpy(race_keyboard_names[81], ".....KEYPAD-3");
    strcpy(race_keyboard_names[82], ".....KEYPAD-0");
    strcpy(race_keyboard_names[83], "...KEYPAD-DEL");
    strcpy(race_keyboard_names[84], ".......SYSREQ");
    strcpy(race_keyboard_names[87], "..........F11");
    strcpy(race_keyboard_names[88], "..........F12");
    strcpy(race_keyboard_names[156], ".KEYPAD-ENTER");
    strcpy(race_keyboard_names[157], "RIGHT CONTROL");
    strcpy(race_keyboard_names[181], ".KEYPAD-SLASH");
    strcpy(race_keyboard_names[183], "........PRTSC");
    strcpy(race_keyboard_names[183], ".....PRINTSCR");
    strcpy(race_keyboard_names[184], "....RIGHT ALT");
    strcpy(race_keyboard_names[199], ".........HOME");
    strcpy(race_keyboard_names[200], ".....UP ARROW");
    strcpy(race_keyboard_names[201], "......PAGE UP");
    strcpy(race_keyboard_names[203], "...LEFT ARROW");
    strcpy(race_keyboard_names[205], "..RIGHT ARROW");
    strcpy(race_keyboard_names[207], "..........END");
    strcpy(race_keyboard_names[208], "...DOWN ARROW");
    strcpy(race_keyboard_names[209], "....PAGE DOWN");
    strcpy(race_keyboard_names[210], "..........INS");
    strcpy(race_keyboard_names[211], "..........DEL");
    memcpy(race_saved_screen, VGA_FRAMEBUFFER, SCREEN_SIZE);
    memcpy(race_palette, track_palette, 768);
    race_palette_fade_step = 0;
    normalize_race_palette();
    for (i = 0; i < 63; ++i) {
        wait_for_tick();
        fade_race_palette_out_step();
    }
    bpa_read("ENGINE.BPA", archive_scratch, "KEYCOM3.BPK");
    bpk_decode(VGA_FRAMEBUFFER, archive_scratch);
    bpa_read("ENGINE.BPA", race_palette, "KEYCOM3.PAL");
    offset = 8 * 320 + 60;
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, "     GLOBAL KEY-DEFINITIONS");
    offset += 12 * 320;
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, "   TAB.............STATUS BAR");
    offset += 6 * 320;
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, "   F1.............INFO SCREEN");
    offset += 6 * 320;
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, "   F2............MUSIC ON/OFF");
    offset += 6 * 320;
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, "   F3..............SFX ON/OFF");
    offset += 6 * 320;
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, "   F4................TEXTURES");
    offset += 6 * 320;
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, "   F5.................SHADOWS");
    offset += 6 * 320;
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, "   P....................PAUSE");
    offset += 16 * 320;
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, "      KEYBOARD DEFINITIONS");
    offset += 12 * 320;
    strcpy(text, "   ACCELERATE...");
    strcat(text, race_keyboard_names[keyboard_accelerate]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   BRAKE........");
    strcat(text, race_keyboard_names[keyboard_brake]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   STEER LEFT...");
    strcat(text, race_keyboard_names[keyboard_left]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   STEER RIGHT..");
    strcat(text, race_keyboard_names[keyboard_right]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   TURBO BOOST..");
    strcat(text, race_keyboard_names[keyboard_turbo]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   MACHINE GUN..");
    strcat(text, race_keyboard_names[keyboard_gun]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   DROP MINE....");
    strcat(text, race_keyboard_names[keyboard_mine]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   HORN.........");
    strcat(text, race_keyboard_names[keyboard_horn]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 16 * 320;
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, "      GAMEPAD DEFINITIONS");
    offset += 12 * 320;
    strcpy(text, "   ACCELERATE...");
    strcat(text, race_joystick_names[joystick_accelerate]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   BRAKE........");
    strcat(text, race_joystick_names[joystick_brake]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   STEER LEFT...");
    strcat(text, race_joystick_names[joystick_left]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   STEER RIGHT..");
    strcat(text, race_joystick_names[joystick_right]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   TURBO BOOST..");
    strcat(text, race_joystick_names[joystick_turbo]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   MACHINE GUN..");
    strcat(text, race_joystick_names[joystick_gun]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    offset += 6 * 320;
    strcpy(text, "   DROP MINE....");
    strcat(text, race_joystick_names[joystick_mine]);
    draw_small_menu_text(VGA_FRAMEBUFFER + offset, text);
    race_palette_fade_step = 0;
    normalize_race_palette();
    for (i = 0; i < 63; ++i) {
        wait_for_tick();
        fade_race_palette_in_step();
    }
    for (i = 0; i < 256; ++i)
        keyboard_state[i] = 0;
    total = 0;
    do {
        poll_joystick_keys();
        for (i = 0; i < 256; ++i)
            total += keyboard_state[i];
    } while (!total);
    race_palette_fade_step = 0;
    normalize_race_palette();
    for (i = 0; i < 63; ++i) {
        wait_for_tick();
        fade_race_palette_out_step();
    }
    bpa_read("ENGINE.BPA", archive_scratch, "INFO2.BPK");
    bpk_decode(VGA_FRAMEBUFFER, archive_scratch);
    bpa_read("ENGINE.BPA", race_palette, "INFO2.PAL");
    race_palette_fade_step = 0;
    normalize_race_palette();
    for (i = 0; i < 63; ++i) {
        wait_for_tick();
        fade_race_palette_in_step();
    }
    for (i = 0; i < 256; ++i)
        keyboard_state[i] = 0;
    total = 0;
    do {
        poll_joystick_keys();
        for (i = 0; i < 256; ++i)
            total += keyboard_state[i];
    } while (!total);
    race_palette_fade_step = 0;
    normalize_race_palette();
    for (i = 0; i < 63; ++i) {
        wait_for_tick();
        fade_race_palette_out_step();
    }
    memcpy(VGA_FRAMEBUFFER, race_saved_screen, SCREEN_SIZE);
    memcpy(race_palette, track_palette, 768);
    race_palette_fade_step = 0;
    normalize_race_palette();
    for (i = 0; i < 63; ++i) {
        wait_for_tick();
        fade_race_palette_in_step();
    }
    for (i = 0; i < 256; ++i)
        keyboard_state[i] = 0;
    if (horizon_view_enabled == 1)
        clear_vga();
}

extern void restore_text_mode(void);
extern void shutdown_multiplayer(void);

void quit_race_on_ctrl_alt_del(void)
{
    restore_keyboard();
    shutdown_runtime();
    restore_text_mode();
    printf("DEATH RALLY Exit: CTRL+ALT+DEL pressed!\n");
    if (multiplayer_enabled)
        shutdown_multiplayer();
    exit(0x70);
}

void fatal_race_hardware_conflict(void)
{
    restore_keyboard();
    shutdown_runtime();
    restore_text_mode();
    printf("DEATH RALLY Error: Hardware conflict.\n");
    printf("Please consult DRHELP.EXE for more information on how to resolve this problem.\n");
    if (multiplayer_enabled)
        shutdown_multiplayer();
    exit(0x70);
}

void capture_race_screenshot(void)
{
    char filename[16], number[4];
    unsigned char blue, red, green;
    int index;
    for (index = 0; index < 100; ++index) {
        itoa(index, number, 10);
        if (strlen(number) != 2) {
            number[1] = number[0];
            number[0] = '0';
            number[2] = 0;
        }
        strcpy(filename, "HS-PIC");
        strcat(filename, number);
        strcat(filename, ".PCX");
        if (get_file_length(filename) < 1)
            break;
    }
    pcx_stream = fopen(filename, "wb");
    fwrite(&race_pcx_header, 1, sizeof(race_pcx_header), pcx_stream);
    for (index = 0; index < 200; ++index)
        encode_pcx_row(VGA_FRAMEBUFFER + index * 320, 320);
    (fputc)(12, pcx_stream);
    for (race_loop_index = 0; race_loop_index <= 255; ++race_loop_index) {
        outp(VGA_DAC_READ_INDEX, race_loop_index);
        red = (unsigned char)(inp(VGA_DAC_DATA) << 2);
        green = (unsigned char)(inp(VGA_DAC_DATA) << 2);
        blue = (unsigned char)(inp(VGA_DAC_DATA) << 2);
        fwrite(&red, 1, 1, pcx_stream);
        fwrite(&green, 1, 1, pcx_stream);
        fwrite(&blue, 1, 1, pcx_stream);
    }
    fclose(pcx_stream);
}


struct ScxHeader { unsigned char data[10]; };
extern const struct ScxHeader race_scx_header;
extern int mask_height;

void capture_track_map_screenshot(void)
{
    char filename[16];
    struct ScxHeader header;
    unsigned char green, blue, red;
    FILE *stream;

    header = race_scx_header;
    strcpy(filename, track_prefix);
    strcat(filename, "-IMA.SCX");
    header.data[4] = (unsigned char)mask_width;
    header.data[5] = (unsigned char)((mask_width >> 8) & 0xff);
    header.data[6] = (unsigned char)mask_height;
    header.data[7] = (unsigned char)((mask_height >> 8) & 0xff);
    stream = fopen(filename, "wb");
    fwrite(&header, 1, 10, stream);
    for (race_loop_index = 0; race_loop_index <= 255; ++race_loop_index) {
        outp(VGA_DAC_READ_INDEX, race_loop_index);
        red = (unsigned char)inp(VGA_DAC_DATA);
        green = (unsigned char)inp(VGA_DAC_DATA);
        blue = (unsigned char)inp(VGA_DAC_DATA);
        fwrite(&red, 1, 1, stream);
        fwrite(&green, 1, 1, stream);
        fwrite(&blue, 1, 1, stream);
    }
    fwrite(track_image, 1, mask_width * mask_height, stream);
    fclose(stream);
}

#include <stdlib.h>
#include <string.h>
#include "drally.h"
#include "race.h"
#include "racerun.h"
#include <math.h>
#include "objects.h"


unsigned char t3d_gen_a1(void);
#pragma aux t3d_gen_a1 = "" parm nomemory [] value [al] modify exact [al];
void t3d_sink_a1(unsigned char v);
#pragma aux t3d_sink_a1 = "" parm nomemory [al] modify exact [];
unsigned short t3d_gen_a2(void);
#pragma aux t3d_gen_a2 = "" parm nomemory [] value [ax] modify exact [ax];
void t3d_sink_a2(unsigned short v);
#pragma aux t3d_sink_a2 = "" parm nomemory [ax] modify exact [];
int t3d_gen_eax(void);
#pragma aux t3d_gen_eax = "" parm nomemory [] value [eax] modify exact [eax];
void t3d_sink_eax(int v);
#pragma aux t3d_sink_eax = "" parm nomemory [eax] modify exact [];
void initialize_race_pickups(void)
{
    int index, column, slot, row;
    for (index = 0; index < 20; ++index)
        race_pickups[index].label_ticks = 0;
    for (column = 0; column < 20; ++column)
        race_pickups[column].kind = 0;
    for (index = 0; index < 20; ++index)
        race_pickups[index].value = 0;
    for (index = 0; index < 20; ++index)
        race_pickups[index].active_kind = 0;
    for (index = 0; index < 20; ++index)
        race_pickups[index].respawn_ticks = rand() % 50 + 100;
    for (index = 0; index < 20; ++index)
        race_pickups[index].frame = 0;
    pickup_spawn_cooldown = 350;
    t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax());
    t3d_sink_a2(t3d_gen_a2()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax());
    t3d_sink_a1(t3d_gen_a1()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_a2(t3d_gen_a2()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax());
    t3d_sink_eax(t3d_gen_eax()); t3d_sink_a2(t3d_gen_a2()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax());
    if (rand() % 4 == 0) {
        slot = rand() % 2 + 12;
        if (race_pickups[slot].x > 0) {
            race_pickups[slot].active_kind = rand() % 2 + 7;
            for (row = 0; row < 16; ++row)
                memcpy(race_pickups[slot].background + row * 16,
                       track_image + race_pickups[slot].x - 8
                           + (race_pickups[slot].y + row - 8) * mask_width, 16);
            index = (((((((((((((((((((((((((((((((((((((((((((((mask_width) ^ 3) + 5)) ^ 6) + 5))
                ^ 9) + 5)) ^ 12) + 5)) ^ 4) + 5)) ^ 7) + 5)) ^ 10) + 5)) ^ 13) + 5)) ^ 5) + 5))
                ^ 8) + 5)) ^ 11) + 5)) ^ 3) + 5)) ^ 6) + 5)) ^ 9) + 5)) ^ 12) + 5);
            for (row = 0; row < 16; ++row)
                for (column = 0; column < 16; ++column)
                    if (*(obstacle_graphics + race_pickups[slot].active_kind * 256 + column + row * 16 - 256))
                        *(track_image + column + race_pickups[slot].x
                            + (row + race_pickups[slot].y - 8) * mask_width - 8) =
                            *(obstacle_graphics + race_pickups[slot].active_kind * 256 + column + row * 16 - 256);
        }
    }
    index = (((((((((((((((((((((((mask_width) ^ 3) + 5)) ^ 6) + 5)) ^ 9) + 5)) ^ 12) + 5))
        ^ 4) + 5)) ^ 7) + 5)) ^ 10) + 5)) ^ 17);
    t3d_sink_eax(t3d_gen_eax()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_a2(t3d_gen_a2()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax());
    t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_a2(t3d_gen_a2()); t3d_sink_a2(t3d_gen_a2()); t3d_sink_eax(t3d_gen_eax());
    t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_a1(t3d_gen_a1());
    t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_eax(t3d_gen_eax());
    t3d_sink_eax(t3d_gen_eax()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_eax(t3d_gen_eax()); t3d_sink_a1(t3d_gen_a1()); t3d_sink_eax(t3d_gen_eax());
    t3d_sink_eax(t3d_gen_eax());
    if (secret_pickup_spawned == 1 && !multiplayer_enabled) {
        row = rand() % 2 + 14;
        if (race_pickups[row].x > 0) {
            race_pickups[row].active_kind = 6;
            for (index = 0; index < 16; ++index)
                memcpy(race_pickups[row].background + index * 16,
                       track_image + race_pickups[row].x - 8
                           + (race_pickups[row].y + index - 8) * mask_width, 16);
            for (index = 0; index < 16; ++index)
                for (column = 0; column < 16; ++column)
                    if (*(obstacle_graphics + race_pickups[row].active_kind * 256 + column + index * 16 - 256))
                        *(track_image + column + race_pickups[row].x
                            + (index + race_pickups[row].y - 8) * mask_width - 8) =
                            *(obstacle_graphics + race_pickups[row].active_kind * 256 + column + index * 16 - 256);
        }
        secret_pickup_spawned = 0;
    }
}

void initialize_race_runtime(void)
{
    race_quit_state = 0;
    camera_x = 0;
    camera_y = 0;
    camera_target_lead_y = 0;
    camera_target_lead_x = 0;
    prev_camera_target_lead_y = 0;
    prev_camera_target_lead_x = 0;
    camera_lead_y = 0;
    viewport_width = 256;
    viewport_half_width = 128;
    viewport_height = 200;
    viewport_half_height = 100;
    hud_panel_width = 64;
    camera_lead_x = 0;
    camera_lead_steps = 0;
    race_time_scale = 3.75 / race_cars[current_racer].accel_rate;
    active_effect_count = 0;
    for (race_loop_index = 0; race_loop_index < 32; race_loop_index++) {
        race_effects[race_loop_index].frame = -1;
    }
    for (race_loop_index = 0; race_loop_index < 32; ++race_loop_index) {
        race_effects[race_loop_index].age = 0;
    }
    eliminated_car_count = 0;
    for (race_loop_index = 0; race_loop_index < 4; ++race_loop_index) {
        race_target_slots[race_loop_index] = -1;
    }
    engine_sound_pitch = 0x28000;
    duke_taunt_played = 0;
    cheat_god_mode = 0;
    cheat_infinite_ammo = 0;
    cheat_infinite_turbo = 0;
    player_turbo_ticks = 0;
    horizon_view_enabled = 0;
    race_finish_countdown = 0;
    race_winner_finished = 0;
    race_frame_counter = 0;
    start_light_stage = 0;
    low_health_warned = 0;
    critical_health_warned = 0;
    lap_record_announce_delay = 0;
    start_horn_played = 0;
    player_ai_autopilot = 0;
    race_elapsed_ticks = 0;
    lap_time_display_ticks = 0;
    current_lap_ticks = 0;
    last_lap_ticks = 0;
    race_clock_ticks = 0;
    pending_race_ticks = 0;
}

void load_track_info(void)
{
    int value, offset, index;

    strcpy(track_archive, track_prefix);
    strcat(track_archive, ".BPA");
    strcpy(track_info_filename, track_prefix);
    strcat(track_info_filename, "-INF.BIN");
    bpa_read(track_archive, archive_scratch, track_info_filename);
    offset = 0;
    memcpy(&mask_width, archive_scratch + offset, 4);
    offset += 4;
    memcpy(&mask_height, archive_scratch + offset, 4);
    offset += 4;
    memcpy((void *)&race_checkpoint_count, archive_scratch + offset, 4);
    offset += 4;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[0].x = value;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[0].y = value;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[0].animation_frame = value;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[1].x = value;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[1].y = value;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[1].animation_frame = value;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[2].x = value;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[2].y = value;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[2].animation_frame = value;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[3].x = value;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[3].y = value;
    memcpy(&value, archive_scratch + offset, 4);
    offset += 4;
    network_race_cars[3].animation_frame = value;
    for (index = 0; index < 16; ++index) {
        memcpy(&race_pickups[index].x, archive_scratch + offset, 4);
        offset += 4;
        memcpy(&race_pickups[index].y, archive_scratch + offset, 4);
        offset += 4;
    }
    for (index = 0; index < 20; ++index) {
        track_obstacles[index].anim_frame = track_obstacles[index].splatted =
            track_obstacles[index].anim_dir = track_obstacles[index].anim_tick = 0;
    }
    for (index = 0; index < 20; ++index) {
        memcpy(&track_obstacles[index].x, archive_scratch + offset, 4);
        offset += 4;
        memcpy(&track_obstacles[index].y, archive_scratch + offset, 4);
        offset += 4;
        memcpy(&track_obstacles[index].sprite_type, archive_scratch + offset, 4);
        offset += 4;
        memcpy(&track_obstacles[index].kind, archive_scratch + offset, 4);
        offset += 4;
    }
    vai_width = mask_width >> 2;
    vai_height = mask_height >> 2;
    lr1_width = vai_width;
    lr1_height = vai_height;
}

void build_track_color_ramp(int color, float red, float green, float blue)
{
    float light_red_step, dark_red_step;
    float dark_blue_step, light_blue_step;
    float light_green_step, dark_green_step;
    int dark, light;

    dark_red_step = (red - red / 10.0) / 5.0;
    dark_green_step = (green - green / 10.0) / 5.0;
    dark_blue_step = (blue - blue / 10.0) / 5.0;
    for (dark = 0; dark < 5; ++dark) {
        track_palette[color * 3] = (red / 10.0 + dark * dark_red_step);
        track_palette[color * 3 + 1] = (green / 10.0 + dark * dark_green_step);
        track_palette[color * 3 + 2] = (blue / 10.0 + dark * dark_blue_step);
        ++color;
    }

    light_red_step = (63.0f - red) / 5.0f;
    light_green_step = (63.0f - green) / 5.0f;
    light_blue_step = (63.0f - blue) / 5.0f;
    for (light = 0; light < 5; ++light) {
        track_palette[color * 3] = (red + light * light_red_step);
        track_palette[color * 3 + 1] = (green + light * light_green_step);
        track_palette[color * 3 + 2] = (blue + light * light_blue_step);
        ++color;
    }
}


#pragma pack(push, 1)
struct InitializedRaceCar {
    int checkpoint;
    int screen_x, screen_y;
    int animation_frame, sprite_offset;
    int wall_hit, col_flag_x, col_flag_y;
    int controls_a[16], controls_b[16];
    int input_head, input_cursor;
    float base_speed, angle, speed, position_x, position_y;
    float slip, steer;
    unsigned char reserved_c4[56];
    float drift_x, drift_y, spin;
    unsigned char flags, order;
    int finished;
    unsigned char reserved_10e[64];
    float previous_x, previous_y, previous_angle;
    int vel_x, vel_y;
    float knockback_x, knockback_y;
    int hit_cooldown, bump_cooldown;
    unsigned char reserved_172[4];
    int hit_x, hit_y, hit_active;
    int ai_reverse_ticks, ai_brake_ticks;
    int ai_overtake_ticks, ai_overtake_dir, ai_stuck_a, ai_stuck_b, armor_flash, max_health;
    int ai_mine_cooldown, mine_ticks, shot_frame, shot_frame_2, shot_frame_3;
    int flame_pending;
    unsigned char reserved_1ba[28];
    int flame_y;
    int burn_frame, burn_ticks;
    int history_a[15], history_b[15];
    unsigned char reserved_25a[240];
    int drug_ticks;
    int spin_ticks, control_sound_active, ai_turbo_active, extra_state;
};
#pragma pack(pop)

struct RaceCarConfiguration {
    int model;
    unsigned char reserved_04[16];
    float base_speed;
    unsigned char reserved_18[32];
    int red, green, blue;
    unsigned char reserved_44[80];
};
struct InitialRaceState {
    unsigned char reserved_00[20];
    int armor;
    unsigned char reserved_18[60];
};

extern struct InitializedRaceCar ci_network_race_cars[];
extern struct RaceCarConfiguration ci_race_cars[];
extern struct InitialRaceState ci_race_states[];
extern int network_racer;

void initialize_race_car_runtime(void)
{
    int i;

    ci_network_race_cars[0].angle = ci_network_race_cars[0].animation_frame * 3.75;
    ci_network_race_cars[0].previous_x = ci_network_race_cars[0].position_x;
    ci_network_race_cars[0].previous_y = ci_network_race_cars[0].position_y;
    ci_network_race_cars[0].previous_angle = ci_network_race_cars[0].angle;
    ci_network_race_cars[0].sprite_offset = ci_network_race_cars[0].animation_frame * 1600;
    ci_network_race_cars[0].flags = 1;
    ci_network_race_cars[0].order = 1;
    ci_network_race_cars[0].drug_ticks = 0;
    if (ci_race_cars[0].model != 6)
        build_track_color_ramp(15, ci_race_cars[0].red, ci_race_cars[0].green, ci_race_cars[0].blue);

    ci_network_race_cars[1].angle = ci_network_race_cars[1].animation_frame * 3.75;
    ci_network_race_cars[1].previous_x = ci_network_race_cars[1].position_x;
    ci_network_race_cars[1].previous_y = ci_network_race_cars[1].position_y;
    ci_network_race_cars[1].previous_angle = ci_network_race_cars[1].angle;
    ci_network_race_cars[1].sprite_offset = ci_network_race_cars[1].animation_frame * 1600 + 153600;
    ci_network_race_cars[1].flags = 1;
    ci_network_race_cars[1].order = 2;
    ci_network_race_cars[1].drug_ticks = 0;
    build_track_color_ramp(25, ci_race_cars[1].red, ci_race_cars[1].green, ci_race_cars[1].blue);

    ci_network_race_cars[2].angle = ci_network_race_cars[2].animation_frame * 3.75;
    ci_network_race_cars[2].previous_x = ci_network_race_cars[2].position_x;
    ci_network_race_cars[2].previous_y = ci_network_race_cars[2].position_y;
    ci_network_race_cars[2].previous_angle = ci_network_race_cars[2].angle;
    ci_network_race_cars[2].sprite_offset = ci_network_race_cars[2].animation_frame * 1600 + 307200;
    ci_network_race_cars[2].flags = 1;
    ci_network_race_cars[2].order = 3;
    ci_network_race_cars[2].drug_ticks = 0;
    build_track_color_ramp(35, ci_race_cars[2].red, ci_race_cars[2].green, ci_race_cars[2].blue);

    ci_network_race_cars[3].angle = ci_network_race_cars[3].animation_frame * 3.75;
    ci_network_race_cars[3].previous_x = ci_network_race_cars[3].position_x;
    ci_network_race_cars[3].previous_y = ci_network_race_cars[3].position_y;
    ci_network_race_cars[3].previous_angle = ci_network_race_cars[3].angle;
    ci_network_race_cars[3].sprite_offset = ci_network_race_cars[3].animation_frame * 1600 + 460800;
    ci_network_race_cars[3].flags = 1;
    ci_network_race_cars[3].order = 4;
    ci_network_race_cars[3].drug_ticks = 0;
    build_track_color_ramp(45, ci_race_cars[3].red, ci_race_cars[3].green, ci_race_cars[3].blue);

    for (network_racer = 0; network_racer < 4; ++network_racer) {
        ci_network_race_cars[network_racer].armor_flash = 0;
        ci_network_race_cars[network_racer].max_health = ci_race_states[network_racer].armor * 5000 + 15000;
        ci_network_race_cars[network_racer].checkpoint = 0;
        ci_network_race_cars[network_racer].speed = 0;
        ci_network_race_cars[network_racer].finished = 0;
        ci_network_race_cars[network_racer].ai_overtake_ticks = 0;
        ci_network_race_cars[network_racer].wall_hit = 0;
        ci_network_race_cars[network_racer].col_flag_x = 0;
        ci_network_race_cars[network_racer].col_flag_y = 0;
        ci_network_race_cars[network_racer].base_speed = ci_race_cars[network_racer].base_speed;
        for (i = 0; i < 16; ++i)
            ci_network_race_cars[network_racer].controls_a[i] = 0;
        for (i = 0; i < 16; ++i)
            ci_network_race_cars[network_racer].controls_b[i] = 0;
        ci_network_race_cars[network_racer].input_head = ci_network_race_cars[network_racer].input_cursor = 0;
        ci_network_race_cars[network_racer].slip = 0.0f;
        ci_network_race_cars[network_racer].steer = 0.0f;
        ci_network_race_cars[network_racer].drift_x = 0.0f;
        ci_network_race_cars[network_racer].drift_y = 0.0f;
        ci_network_race_cars[network_racer].spin = 0.0f;
        ci_network_race_cars[network_racer].hit_active = 0;
        ci_network_race_cars[network_racer].ai_reverse_ticks = 0;
        ci_network_race_cars[network_racer].ai_brake_ticks = 0;
        ci_network_race_cars[network_racer].ai_stuck_a = 0;
        ci_network_race_cars[network_racer].ai_stuck_b = 0;
        ci_network_race_cars[network_racer].knockback_x = 0.0f;
        ci_network_race_cars[network_racer].knockback_y = 0.0f;
        ci_network_race_cars[network_racer].hit_cooldown = 0;
        ci_network_race_cars[network_racer].bump_cooldown = 0;
        ci_network_race_cars[network_racer].mine_ticks = 0;
        ci_network_race_cars[network_racer].ai_mine_cooldown = 0;
        ci_network_race_cars[network_racer].shot_frame = 0;
        ci_network_race_cars[network_racer].shot_frame_2 = 0;
        ci_network_race_cars[network_racer].shot_frame_3 = 0;
        for (track_palette_count = 0; track_palette_count < 15; ++track_palette_count)
            ci_network_race_cars[network_racer].history_a[track_palette_count] = 0;
        for (track_palette_count = 0; track_palette_count < 15; ++track_palette_count)
            ci_network_race_cars[network_racer].history_b[track_palette_count] = 0;
        ci_network_race_cars[network_racer].flame_pending = 0;
        ci_network_race_cars[network_racer].burn_frame = 0;
        ci_network_race_cars[network_racer].burn_ticks = 0;
        ci_network_race_cars[network_racer].spin_ticks = 0;
        ci_network_race_cars[network_racer].control_sound_active = 0;
        ci_network_race_cars[network_racer].ai_turbo_active = 0;
        ci_network_race_cars[network_racer].extra_state = 0;

    }
}


extern float vertex_normal_z[75];
extern float vertex_normal_x[75];
extern float vertex_normal_y[75];

void compute_track_vertex_shades(void)
{
    double _kc0;
    double _q2;
    double nx;
    float _fz15;
    double x1;
    float _fy10;
    double z0;
    float _fz2;
    double y2;
    int _d1;
    float _fx10;
    double x2;
    double y1;
    double nz;
    int _d2;
    float _fy2;
    int _d0;
    int i;
    float _fx2;
    double z1;
    double len_sq;
    double scale;
    double ny;
    double x0;
    double y0;
    double z2;

    _kc0 = 3.0;
    for (track_object_index = 0; track_object_index < track_object_count; ++track_object_index) {
        _d2 = 0;
        i = _d2;
        for (i = 0; i < track_objects[track_object_index].vertex_count; ++i)
            track_vertex_shades[track_object_index][i] = 0;
        for (i = 0; i < track_objects[track_object_index].polygon_count; ++i) {
            ++track_vertex_shades[track_object_index][track_objects[track_object_index].poly_v0[i]];
            ++track_vertex_shades[track_object_index][track_objects[track_object_index].poly_v1[i]];
            ++track_vertex_shades[track_object_index][track_objects[track_object_index].poly_v2[i]];
        }
        _d1 = track_object_count + 1;
        i = _d1;
        for (i = 0; i < track_objects[track_object_index].vertex_count; ++i) {
            vertex_normal_x[i] = 0.0f;
            vertex_normal_y[i] = 0.0f;
            vertex_normal_z[i] = 0.0f;
        }
        _d0 = track_object_count + 2;
        i = _d0;
        for (i = 0; i < track_objects[track_object_index].polygon_count; ++i) {
            int _iz0;
            x0 = (track_objects[track_object_index].vertex_x[track_objects[track_object_index].poly_v0[i]] / 256.0);
            x1 = (track_objects[track_object_index].vertex_x[track_objects[track_object_index].poly_v1[i]] / 256.0);
            x2 = (track_objects[track_object_index].vertex_x[track_objects[track_object_index].poly_v2[i]] / 256.0);
            _q2 = track_objects[track_object_index].vertex_y[track_objects[track_object_index].poly_v0[i]];
            y0 = _q2 / 256.0;
            y1 = (track_objects[track_object_index].vertex_y[track_objects[track_object_index].poly_v1[i]] / 256.0);
            y2 = (track_objects[track_object_index].vertex_y[track_objects[track_object_index].poly_v2[i]] / 256.0);
            _iz0 = track_objects[track_object_index].vertex_depth[track_objects[track_object_index].poly_v0[i]] - 256;
            z0 = _iz0;
            z1 = (track_objects[track_object_index].vertex_depth[track_objects[track_object_index].poly_v1[i]] - 256);
            z2 = (track_objects[track_object_index].vertex_depth[track_objects[track_object_index].poly_v2[i]] - 256);
            nx = (y1 - y0) * (z2 - z0) - (y2 - y0) * (z1 - z0);
            ny = (z1 - z0) * (x2 - x0) - (z2 - z0) * (x1 - x0);
            nz = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
            len_sq = nx * nx + ny * ny + nz * nz;
            if (len_sq > 1.0) {
                scale = sqrt(10000.0 / len_sq);
                nx *= scale;
                ny *= scale;
                nz *= scale;
            } else {
                nx = 100.0;
                ny = 100.0;
                nz = 100.0;
                x2 = 1.0;
            }
            vertex_normal_x[track_objects[track_object_index].poly_v0[i]] += nx;
            vertex_normal_x[track_objects[track_object_index].poly_v1[i]] += nx;
            vertex_normal_x[track_objects[track_object_index].poly_v2[i]] += nx;
            vertex_normal_y[track_objects[track_object_index].poly_v0[i]] += ny;
            vertex_normal_y[track_objects[track_object_index].poly_v1[i]] += ny;
            vertex_normal_y[track_objects[track_object_index].poly_v2[i]] += ny;
            vertex_normal_z[track_objects[track_object_index].poly_v0[i]] += nz;
            vertex_normal_z[track_objects[track_object_index].poly_v1[i]] += nz;
            vertex_normal_z[track_objects[track_object_index].poly_v2[i]] += nz;
        }
        for (i = 0; i < track_objects[track_object_index].vertex_count; ++i) {
            double _q1;
            if (track_vertex_shades[track_object_index][i] >= 1) {
                vertex_normal_x[i] /= track_vertex_shades[track_object_index][i];
                vertex_normal_y[i] /= track_vertex_shades[track_object_index][i];
                vertex_normal_z[i] /= track_vertex_shades[track_object_index][i];
            }
            len_sq = vertex_normal_x[i] * vertex_normal_x[i] + vertex_normal_y[i] * vertex_normal_y[i] + vertex_normal_z[i] * vertex_normal_z[i];
            if (len_sq < 1.0)
                len_sq = 1.0;
            _q1 = 10000.0 / len_sq;
            vertex_normal_x[i] *= sqrt(_q1);
            vertex_normal_y[i] *= sqrt(_q1);
            vertex_normal_z[i] *= sqrt(_q1);
            if (vertex_normal_x[i] * vertex_normal_x[i] + vertex_normal_y[i] * vertex_normal_y[i] + vertex_normal_z[i] * vertex_normal_z[i] < 1.0)
                vertex_normal_x[i] += 1;
            _fx2 = vertex_normal_x[i] * vertex_normal_x[i];
            _fy2 = vertex_normal_y[i] * vertex_normal_y[i];
            _fz2 = vertex_normal_z[i] * vertex_normal_z[i];
            _fx10 = vertex_normal_x[i] * -10;
            _fy10 = vertex_normal_y[i] * -10;
            _fz15 = vertex_normal_z[i] * -15;
            if ((_fx10 + _fy10 + _fz15) / (sqrt(_fx2 + _fy2 + _fz2) * sqrt(350.0)) > 0.0)
                track_vertex_shades[track_object_index][i] = ((_fx10 + _fy10 + _fz15) / (sqrt(_fx2 + _fy2 + _fz2) * sqrt(350.0))) * 5.0 + _kc0;
            else
                track_vertex_shades[track_object_index][i] = ((_fx10 + _fy10 + _fz15) / (sqrt(_fx2 + _fy2 + _fz2) * sqrt(425.0))) * 3.0 + 3.0;
        }
        i = track_object_count + 4;
        i = track_object_count + 5;
    }
}

void build_track_polygon_links(void)
{
    for (track_object_index = 0; track_object_index < track_object_count;
         ++track_object_index) {
        for (track_vertex_index = 0;
             track_vertex_index < track_objects[track_object_index].polygon_count;
             ++track_vertex_index)
            track_polygon_links[track_object_index][track_vertex_index] = -1;
    }

    for (track_object_index = 0; track_object_index < track_object_count;
         ++track_object_index) {
        for (track_vertex_index = 0;
             track_vertex_index < track_objects[track_object_index].polygon_count;
             ++track_vertex_index) {
            for (track_decoration_index = 0;
                 track_decoration_index < track_decoration_count;
                 ++track_decoration_index) {
                if (track_object_index == track_decorations[track_decoration_index].object_index
                    && track_vertex_index == track_decorations[track_decoration_index].polygon_index) {
                    /* Repeated matches overwrite the preceding slot, not the first-match slot. */
                    if (track_polygon_links[track_object_index][track_vertex_index] != -1)
                        track_polygon_links[track_object_index][track_vertex_index - 1] = track_decoration_index;
                    else
                        track_polygon_links[track_object_index][track_vertex_index] = track_decoration_index;
                }
            }
        }
    }
}

unsigned char t3d_gen_u1(void);
#pragma aux t3d_gen_u1 = "" value [al] modify exact [al];
void t3d_use_u1(unsigned char x);
#pragma aux t3d_use_u1 = "" parm nomemory [al] modify exact [al];
double t3d_gen_u8(void);
#pragma aux t3d_gen_u8 = "" value [8087] modify exact [8087];
void t3d_use_u8(double x);
#pragma aux t3d_use_u8 = "" parm nomemory [8087] modify exact [8087];
int t3d_to_ecx(int x);
#pragma aux t3d_to_ecx = "" parm nomemory [ecx] value [ecx] modify nomemory exact [];
unsigned char *t3d_to_ecx_p(unsigned char *p);
#pragma aux t3d_to_ecx_p = "" parm nomemory [ecx] value [ecx] modify nomemory exact [];
unsigned char *t3d_to_edx_p(unsigned char *p);
#pragma aux t3d_to_edx_p = "" parm nomemory [edx] value [edx] modify nomemory exact [];
void reverse_track_data(void)
{
    int i, j, k;
    float ftemp;
    int temp;
    for (i = 0; i < (mask_width * mask_height) / 2; ++i) {
        temp = *(track_image + i);
        *(track_image + i) = *(track_image + mask_width * mask_height - 1 - i);
        *(track_image + mask_width * mask_height - 1 - i) = temp;
    }
    for (i = 0; i < (mask_width * mask_height) / 2; ++i) {
        temp = *(mask_buffer + i);
        *(mask_buffer + i) = *(mask_buffer + mask_width * mask_height - 1 - i);
        *(mask_buffer + mask_width * mask_height - 1 - i) = temp;
    }
    for (i = 0; i < (vai_width * vai_height) / 2; ++i) {
        temp = *(vai_buffer + i);
        *(vai_buffer + i) = *(vai_buffer + vai_width * vai_height - 1 - i);
        *(vai_buffer + vai_width * vai_height - 1 - i) = temp;
    }
    for (i = 0; i < (lr1_width * lr1_height) / 2; ++i) {
        temp = *(lr1_buffer + i);
        *(lr1_buffer + i) = *(lr1_buffer + lr1_width * lr1_height - 1 - i);
        *(lr1_buffer + lr1_width * lr1_height - 1 - i) = temp;
    }
    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 76800; ++j) {
            temp = *(race_car_graphics + i * 153600 + j);
            *(race_car_graphics + i * 153600 + j) = *(race_car_graphics + i * 153600 + 153599 - j);
            *(race_car_graphics + i * 153600 + 153599 - j) = temp;
        }
        for (j = 0; j < 24; ++j) {
            for (k = 0; k < 1600; ++k) {
                temp = *(race_car_graphics + i * 153600 + j * 1600 + k);
                *(race_car_graphics + i * 153600 + j * 1600 + k) = *(race_car_graphics + i * 153600 + (47 - j) * 1600 + k);
                *(race_car_graphics + i * 153600 + (47 - j) * 1600 + k) = temp;
            }
        }
        for (j = 48; j < 72; ++j) {
            for (k = 0; k < 1600; ++k) {
                temp = *(race_car_graphics + i * 153600 + j * 1600 + k);
                *(race_car_graphics + i * 153600 + (j * 1600 + k)) = *(race_car_graphics + i * 153600 + ((143 - j) * 1600 + k));
                *(race_car_graphics + i * 153600 + (143 - j) * 1600 + k) = temp;
            }
        }
    }
    t3d_use_u1(t3d_gen_u1());
    for (i = 0; i < 36; ++i) {
        for (j = 0; j < 128; ++j) {
            temp = *(pedestrian_graphics + i * 256 + j);
            *t3d_to_ecx_p(pedestrian_graphics + i * 256 + j) = *(pedestrian_graphics + i * 256 + 255 - j);
            *(pedestrian_graphics + i * 256 + 255 - j) = temp;
        }
    }
    for (i = 0; i < 4; ++i) {
        temp = network_race_cars[i].x;
        network_race_cars[i].x = mask_width - 1 - temp;
        temp = network_race_cars[i].y;
        network_race_cars[i].y = mask_height - 1 - temp;
        temp = network_race_cars[i].animation_frame - 48;
        network_race_cars[i].animation_frame = temp;
        if (network_race_cars[i].animation_frame < 0)
            network_race_cars[i].animation_frame = 95 - ((network_race_cars[i].animation_frame) < 0 ? -(network_race_cars[i].animation_frame) : (network_race_cars[i].animation_frame));
        network_race_cars[i].angle = network_race_cars[i].animation_frame * 3.75;
        network_race_cars[i].prev_angle = network_race_cars[i].animation_frame * 3.75;
        network_race_cars[i].sprite_offset = i * 153600 + network_race_cars[i].animation_frame * 1600;
    }
    for (i = 0; i < 16; ++i) {
        temp = race_pickups[i].x;
        if (race_pickups[i].x > 0)
            race_pickups[i].x = mask_width - 1 - temp;
        temp = race_pickups[i].y;
        if (race_pickups[i].y > 0)
            race_pickups[i].y = mask_height - 1 - temp;
    }
    for (i = 0; i < 20; ++i) {
        temp = track_obstacles[i].x;
        if (track_obstacles[i].x > 0)
            track_obstacles[i].x = mask_width - 1 - temp - 16;
        temp = track_obstacles[i].y;
        if (track_obstacles[i].y > 0)
            track_obstacles[i].y = mask_height - 1 - temp - 16;
    }
    for (i = 0; i < shadow_vertex_count; ++i) {
        shadow_vertex_x[i] = mask_width - 1 - shadow_vertex_x[i];
        shadow_vertex_y[i] = mask_height - 1 - shadow_vertex_y[i];
    }
    t3d_use_u1(t3d_gen_u1());
    for (i = 0; i < track_object_count; ++i) {
        for (j = 0; j < track_objects[i].vertex_count; ++j)
            track_objects[i].vertex_x[j] = -track_objects[i].vertex_x[j];
        for (j = 0; j < track_objects[i].vertex_count; ++j)
            track_objects[i].vertex_y[j] = -track_objects[i].vertex_y[j];
        ftemp = track_objects[i].min_x;
        track_objects[i].min_x = -track_objects[i].max_x;
        track_objects[i].max_x = -ftemp;
        ftemp = track_objects[i].min_y;
        track_objects[i].min_y = -track_objects[i].max_y;
        track_objects[i].max_y = -ftemp;
        track_objects[i].world_x = mask_width - 1 - track_objects[i].world_x;
        track_objects[i].world_y = mask_height - 1 - track_objects[i].world_y;
    }
    t3d_use_u8(t3d_gen_u8()); t3d_use_u8(t3d_gen_u8()); t3d_use_u8(t3d_gen_u8());
    for (i = 0; i < track_decoration_count; ++i) {
        k = (mask_width - 1) << 8;
        ftemp = track_decorations[i].x;
        track_decorations[i].x = ((mask_width - 1) << 8) - ftemp - track_decorations[i].width * track_decorations[i].depth;
        ftemp = track_decorations[i].y;
        track_decorations[i].y = ((mask_height - 1) << 8) - ftemp - track_decorations[i].height * track_decorations[i].depth;
    }
    for (i = 0; i < track_decoration_count; ++i) {
        for (j = 0; j < (track_decorations[i].width * track_decorations[i].height) / 2; j = t3d_to_ecx(j + 1)) {
            temp = *(track_scene_textures + track_decorations[i].texture_offset + j);
            *(track_scene_textures + track_decorations[i].texture_offset + j) =
                *(track_scene_textures + track_decorations[i].texture_offset + track_decorations[i].width * track_decorations[i].height - 1 - j);
            *(t3d_to_edx_p(track_scene_textures) + track_decorations[i].texture_offset + track_decorations[i].width * track_decorations[i].height - 1 - j) = temp;
        }
        t3d_use_u8(t3d_gen_u8()); t3d_use_u8(t3d_gen_u8()); t3d_use_u1(t3d_gen_u1()); t3d_use_u1(t3d_gen_u1()); t3d_use_u1(t3d_gen_u1()); t3d_use_u1(t3d_gen_u1()); t3d_use_u1(t3d_gen_u1()); t3d_use_u1(t3d_gen_u1());
    }
    t3d_use_u8(t3d_gen_u8()); t3d_use_u1(t3d_gen_u1());
}

extern float car_lateral_force;

#define ABS(v) ((v) < 0 ? -(v) : (v))

void update_ai_car_controls(void)
{
    int px4;
    int py6;
    int y;
    int px2;
    int px5;
    int y2;
    int x1;
    unsigned char lr1_l;
    int px3;
    int vai;
    int x2;
    int flag;
    unsigned char lr1_r;
    int y1;
    int py3;
    int i;
    int i6;
    int dy2;
    int dx2;
    int dx;
    int dy;
    int py2;
    int px6;
    int py5;
    int py4;
    int x;

    car_lateral_force = 0.0f;
    x = (int)(network_race_cars[network_racer].x
              + sin((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 35.0);
    y = (int)(network_race_cars[network_racer].y
              + cos((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 35.0);
    for (i = 0; i < race_car_count; ++i) {
        if (i != network_racer) {
            dx = x - (int)network_race_cars[i].x;
            dy = y - (int)network_race_cars[i].y;
            if (ABS(dx) < 20 && ABS(dy) < 20
                && *(race_car_graphics + network_race_cars[i].sprite_offset
                     + dx + 20 + (dy + 20) * 40) > 3) {
                if (network_race_cars[network_racer].ai_overtake_ticks == 0
                    && network_race_cars[network_racer].finished == 0)
                    network_race_cars[network_racer].ai_overtake_ticks = 100;
            }
        }
    }

    px2 = (int)(network_race_cars[network_racer].x
                + sin((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 25.0);
    py2 = (int)(network_race_cars[network_racer].y
                + cos((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 25.0);
    for (i = 0; i < active_effect_count; ++i) {
        dx2 = px2 - race_effects[i].x;
        dy2 = py2 - race_effects[i].y;
        if (ABS(dx2) < 20 && ABS(dy2) < 20) {
            if (network_race_cars[network_racer].ai_overtake_ticks == 0
                && network_race_cars[network_racer].finished == 0)
                network_race_cars[network_racer].ai_overtake_ticks = 60;
        }
    }

    if (network_race_cars[network_racer].ai_stuck_a > 5
        && network_race_cars[network_racer].ai_brake_ticks == 0)
        network_race_cars[network_racer].ai_brake_ticks = 100;
    if (network_race_cars[network_racer].ai_stuck_b > 3
        && network_race_cars[network_racer].ai_overtake_ticks == 0)
        network_race_cars[network_racer].ai_overtake_ticks = 100;

    x1 = (int)(network_race_cars[network_racer].x
               + sin((network_race_cars[network_racer].angle + 180.0f + 26.0f) * 3.14159265359 / 180.0) * 40.0);
    y1 = (int)(network_race_cars[network_racer].y
               + cos((network_race_cars[network_racer].angle + 180.0f + 26.0f) * 3.14159265359 / 180.0) * 40.0);
    x2 = (int)(network_race_cars[network_racer].x
               + sin((network_race_cars[network_racer].angle + 180.0f - 26.0f) * 3.14159265359 / 180.0) * 40.0);
    y2 = (int)(network_race_cars[network_racer].y
               + cos((network_race_cars[network_racer].angle + 180.0f - 26.0f) * 3.14159265359 / 180.0) * 40.0);
    if (x1 > mask_width - 1) x1 = mask_width - 1;
    if (x1 < 0) x1 = 0;
    if (x2 > mask_width - 1) x2 = mask_width - 1;
    if (x2 < 0) x2 = 0;
    if (y1 > mask_height - 1) y1 = mask_height - 1;
    if (y1 < 0) y1 = 0;
    if (y2 > mask_height - 1) y2 = mask_height - 1;
    if (y2 < 0) y2 = 0;

    lr1_l = *(lr1_buffer + (x1 >> 2) + (y1 >> 2) * lr1_width);
    lr1_r = *(lr1_buffer + (x2 >> 2) + (y2 >> 2) * lr1_width);
    network_race_cars[network_racer].control_flags[race_control_tick] = 0;

    flag = 0;
    for (i = 560; i >= 60; i -= 60)
        if (network_race_cars[network_racer].drug_ticks > i - 30
            && network_race_cars[network_racer].drug_ticks < i)
            flag = 1;
    if (flag && network_race_cars[network_racer].finished == 0
        && race_cars[network_racer].damage > 0)
        network_race_cars[network_racer].control_flags[race_control_tick] |= 4;

    flag = 0;
    for (i = 530; i >= 30; i -= 60)
        if (network_race_cars[network_racer].drug_ticks > i - 30
            && network_race_cars[network_racer].drug_ticks < i)
            flag = 1;
    if (flag && network_race_cars[network_racer].finished == 0
        && race_cars[network_racer].damage > 0)
        network_race_cars[network_racer].control_flags[race_control_tick] |= 8;

    if (network_race_cars[network_racer].ai_reverse_ticks < 100) {
        vai = *(vai_buffer + ((int)network_race_cars[network_racer].x >> 2)
                + ((int)network_race_cars[network_racer].y >> 2) * vai_width);
        lr1_l = 16 - lr1_l;
        lr1_r = 16 - lr1_r;
        if (race_cars[network_racer].max_speed > 0.0f
            || network_race_cars[network_racer].speed > 0.5f) {
            if (network_race_cars[network_racer].ai_overtake_ticks == 0) {
                if (lr1_l > 9)
                    network_race_cars[network_racer].control_flags[race_control_tick] |= 8;
                if (lr1_r < 7)
                    network_race_cars[network_racer].control_flags[race_control_tick] |= 4;
            } else {
                if (lr1_l > track_overtaking_data[vai] + 1)
                    network_race_cars[network_racer].control_flags[race_control_tick] |= 8;
                if (lr1_r < track_overtaking_data[vai] - 1)
                    network_race_cars[network_racer].control_flags[race_control_tick] |= 4;
            }
        }
        if (rand() % 2 == 0 && network_race_cars[network_racer].ai_stuck_b > 3
            && network_race_cars[network_racer].finished == 0
            && race_cars[network_racer].damage > 0)
            network_race_cars[network_racer].control_flags[race_control_tick] |= 8;
        if (race_cars[network_racer].max_speed * track_driving_data[vai]
            > network_race_cars[network_racer].speed
            && network_race_cars[network_racer].ai_brake_ticks == 0)
            network_race_cars[network_racer].control_flags[race_control_tick] |= 1;
        network_race_cars[network_racer].ai_turn_rate =
            race_cars[network_racer].accel_rate * track_driver_directions[vai];
    } else {
        if (network_race_cars[network_racer].ai_reverse_ticks > 148
            && network_race_cars[network_racer].speed > 0.5f)
            network_race_cars[network_racer].control_flags[race_control_tick] |= 2;
        if (network_race_cars[network_racer].ai_reverse_ticks < 148)
            network_race_cars[network_racer].control_flags[race_control_tick] |= 4;
        if (network_race_cars[network_racer].ai_brake_ticks > 0)
            network_race_cars[network_racer].control_flags[race_control_tick] = 2;
    }

    if (network_race_cars[network_racer].ai_overtake_ticks > 0)
        network_race_cars[network_racer].control_flags[race_control_tick] |= 0x10;
    if (network_race_cars[network_racer].ai_reverse_ticks > 0)
        network_race_cars[network_racer].ai_reverse_ticks--;
    if (network_race_cars[network_racer].ai_brake_ticks > 0)
        network_race_cars[network_racer].ai_brake_ticks--;
    if (network_race_cars[network_racer].ai_overtake_ticks > 0)
        network_race_cars[network_racer].ai_overtake_ticks--;

    px3 = (int)(network_race_cars[network_racer].x
                + sin(network_race_cars[network_racer].angle * 3.14159265359 / 180.0) * 55.0);
    py3 = (int)(network_race_cars[network_racer].y
                + cos(network_race_cars[network_racer].angle * 3.14159265359 / 180.0) * 55.0);
    for (i = 0; i < race_car_count; ++i) {
        if (i != network_racer) {
            dx = px3 - (int)network_race_cars[i].x;
            dy = py3 - (int)network_race_cars[i].y;
            if (ABS(dx) < 20 && ABS(dy) < 20
                && network_race_cars[network_racer].ai_mine_cooldown == 0) {
                network_race_cars[network_racer].control_flags[race_control_tick] |= 0x40;
                network_race_cars[network_racer].ai_mine_cooldown = 350;
            }
        }
    }
    if (network_race_cars[network_racer].ai_mine_cooldown > 0)
        network_race_cars[network_racer].ai_mine_cooldown--;

    px4 = (int)(network_race_cars[network_racer].x
                + sin((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 20.0);
    py4 = (int)(network_race_cars[network_racer].y
                + cos((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 20.0);
    for (i = 0; i < race_car_count; ++i) {
        if (i != network_racer) {
            dx = px4 - (int)network_race_cars[i].x;
            dy = py4 - (int)network_race_cars[i].y;
            if (ABS(dx) < 20 && ABS(dy) < 20)
                network_race_cars[network_racer].control_flags[race_control_tick] |= 0x20;
        }
    }

    px5 = (int)(network_race_cars[network_racer].x
                + sin((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 50.0);
    py5 = (int)(network_race_cars[network_racer].y
                + cos((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 50.0);
    for (i = 0; i < race_car_count; ++i) {
        if (i != network_racer) {
            dx = px5 - (int)network_race_cars[i].x;
            dy = py5 - (int)network_race_cars[i].y;
            if (ABS(dx) < 20 && ABS(dy) < 20)
                network_race_cars[network_racer].control_flags[race_control_tick] |= 0x20;
        }
    }

    px6 = (int)(network_race_cars[network_racer].x
                + sin((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 80.0);
    py6 = (int)(network_race_cars[network_racer].y
                + cos((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 80.0);
    for (i6 = 0; i6 < race_car_count; ++i6) {
        if (i6 != network_racer) {
            dx = px6 - (int)network_race_cars[i6].x;
            dy = py6 - (int)network_race_cars[i6].y;
            if (ABS(dx) < 20 && ABS(dy) < 20)
                network_race_cars[network_racer].control_flags[race_control_tick] |= 0x20;
        }
    }

    if (network_race_cars[network_racer].ai_overtake_ticks == 70 && rand() % 5 == 0)
        network_race_cars[network_racer].ai_turbo_active = 1;
    if (network_race_cars[network_racer].ai_overtake_ticks == 0)
        network_race_cars[network_racer].ai_turbo_active = 0;
    if (network_race_cars[network_racer].ai_turbo_active == 1)
        network_race_cars[network_racer].control_flags[race_control_tick] |= 0x42;
}


struct CatchupTable { float v[3][2]; };
extern const struct CatchupTable catchup_behind_init;
extern const struct CatchupTable catchup_ahead_init;
#undef POSITION
#define POSITION(car) (network_race_cars[car].lap * sections + \
                      network_race_cars[car].checkpoint)

void update_catchup_speed(void)
{
    int sections = race_checkpoint_count;
    struct CatchupTable behind = catchup_behind_init;
    struct CatchupTable ahead = catchup_ahead_init;
    int level;
    float factor;
    if (current_racer == 0)
        level = race_states[1].difficulty;
    else
        level = race_states[0].difficulty;
    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        factor = 1.0f;
        if ((network_racer != current_racer || player_ai_autopilot != 0) &&
                race_cars[network_racer].damage > 0) {
            if (POSITION(network_racer) == POSITION(current_racer) - 1)
                factor = 1.0 + behind.v[level][0];
            if (POSITION(network_racer) <= POSITION(current_racer) - 2)
                factor = 1.0 + behind.v[level][1];
            if (selected_race_class != 2) {
                if (POSITION(network_racer) == POSITION(current_racer) + 1)
                    factor = 1.0 - ahead.v[level][0];
                if (POSITION(network_racer) >= POSITION(current_racer) + 2)
                    factor = 1.0 - ahead.v[level][1];
            }
        }
        race_cars[network_racer].max_speed =
            race_cars[network_racer].base_max_speed * factor;
    }
    race_checkpoint_count = sections;
}


#undef PI
#define PI 3.14159265359
struct PhysicsRaceCarVisual {
    int model;
    float max_speed;
    float base_max_speed;
    float tire_grip;
    float weight;
    float accel_rate;
    int damage;
    int armor;
    int drunk;
    int special_sprite;
    int side_bomb_count;
    int board_variant;
    int ammo;
    int turbo_fuel;
    int color_r;
    int color_g;
    int color_b;
    char name[12];
    int money_pickups;
    int finish_position;
    int turbo_active;
    int flame_frame_count;
    int flame_index;
    int flame_x[4];
    int flame_y[4];
    int flame_types[4];
};

#pragma pack(push, 1)
struct PhysicsRaceCar {
    int checkpoint;
    int screen_x;
    int screen_y;
    int animation_frame;
    int sprite_offset;
    int wall_hit;
    int col_flag_x;
    int col_flag_y;
    int control_flags[34];
    float ai_turn_rate;
    float angle;
    float speed;
    float x;
    float y;
    float slip;
    float steer;
    float s1_x;
    float s1_y;
    float s2_x;
    float s2_y;
    float s3_x;
    float s3_y;
    float s4_x;
    float s4_y;
    float s5_x;
    float s5_y;
    float s6_x;
    float s6_y;
    float s7_x;
    float s7_y;
    float drift_x;
    float drift_y;
    float spin;
    unsigned char lap;
    unsigned char race_position;
    int finished;
    unsigned char reserved_10e[64];
    float prev_x;
    float prev_y;
    float prev_angle;
    float vel_x;
    float vel_y;
    float jitter_x;
    float jitter_y;
    int jitter_radius;
    int jitter_tries;
    int hit_x;
    int hit_y;
    unsigned char reserved_17a[4];
    int ai_reverse_ticks;
    int ai_brake_ticks;
    int ai_overtake_ticks;
    unsigned char reserved_18a[4];
    int wall_surface;
    int wall_hits;
    unsigned char reserved_19a[12];
    int ai_mine_cooldown;
    int mine_ticks;
    int shot_frame;
    int shot_frame_2;
    int shot_frame_3;
    int flame_pending;
    int shot_x;
    int shot_y;
    int shot_x_2;
    int shot_y_2;
    int shot_x_3;
    int shot_y_3;
    int flame_x;
    int flame_y;
    int burn_frame;
    unsigned burn_ticks;
    int smoke_frame[15];
    int smoke_frame_2[15];
    int smoke_x[15];
    int smoke_x_2[15];
    int smoke_y[15];
    int smoke_y_2[15];
    unsigned char reserved_34a[4];
    int drug_ticks;
    int spin_ticks;
    int control_sound_active;
    int ai_turbo_active;
};
#pragma pack(pop)


extern float car_lateral_force;
extern float car_lateral_vel_x;
extern float car_lateral_vel_y;
extern int race_hit_cx;
extern int race_hit_cy;
extern unsigned char *mask_buffer;
#define CP_RC ((struct PhysicsRaceCarVisual *)race_cars)
#define CP_NRC ((struct PhysicsRaceCar *)network_race_cars)
#ifdef __WATCOMC__
int check_car_wall_mask(unsigned char *mask_ptr, unsigned char *spr_ptr);
#pragma aux check_car_wall_mask = \
    "mov esi, 15" \
    "xor edx, edx" \
    "xor eax, eax" \
    "row_loop:" \
    "xor ecx, ecx" \
    "col_loop:" \
    "cmp byte ptr [ebx], 3" \
    "jle next_px" \
    "mov al, [edi]" \
    "and al, 15" \
    "cmp al, 4" \
    "jge next_px" \
    "mov esi, eax" \
    "mov race_hit_cx, ecx" \
    "mov race_hit_cy, edx" \
    "jmp done_chk" \
    "next_px:" \
    "inc edi" \
    "inc ebx" \
    "inc ecx" \
    "cmp ecx, 40" \
    "jnz col_loop" \
    "add edi, mask_width" \
    "sub edi, 40" \
    "inc edx" \
    "cmp edx, 40" \
    "jnz row_loop" \
    "done_chk:" \
    parm [edi] [ebx] value [esi] modify [eax ebx ecx edx esi edi];
#else
static int check_car_wall_mask(unsigned char *mask_ptr, unsigned char *spr_ptr)
{
    int row, col;
    for (row = 0; row < 40; row++) {
        for (col = 0; col < 40; col++) {
            if ((signed char)*spr_ptr > 3) {
                unsigned char v = *mask_ptr & 15;
                if (v < 4) {
                    race_hit_cx = col;
                    race_hit_cy = row;
                    return (int)v;
                }
            }
            mask_ptr++;
            spr_ptr++;
        }
        mask_ptr += mask_width - 40;
    }
    return 15;
}
#endif

/* Zero-byte Watcom 10.6 temp-list / SEGS / FinalSortTemps scheduling hints. */
int _g0d(void);
#pragma aux _g0d = "" value [eax] modify exact [];
void _g1d(int x);
#pragma aux _g1d = "" parm [eax] modify exact [];
short _g0w(void);
#pragma aux _g0w = "" value [ax] modify exact [];
void _g1w(short x);
#pragma aux _g1w = "" parm [ax] modify exact [];
char _g0b(void);
#pragma aux _g0b = "" value [al] modify exact [];
void _g1b(char x);
#pragma aux _g1b = "" parm [al] modify exact [];
#define G4() _g1d(_g0d());
#define G2() _g1w(_g0w());
#define G1() _g1b(_g0b());

void update_car_physics(void)
{
    float scale, vx2, vy0, vx0, vy2, abs_slip;
    float abs_speed, max_x, max_y;
    int m4, m1, m6, m2, m7, m5, m3;
    int idx, hit;
    unsigned char *mp;
    int ry;

    car_lateral_force = 0.0f;
    CP_NRC[network_racer].vel_y = 0.0f;
    CP_NRC[network_racer].vel_x = CP_NRC[network_racer].vel_y;
    CP_NRC[network_racer].speed -= CP_NRC[network_racer].speed / 50.0f;

    if (CP_RC[network_racer].damage > 0) {
        if (!CP_NRC[network_racer].finished) {
            if (CP_NRC[network_racer].control_flags[race_control_tick] & 1) {
                if ((CP_NRC[network_racer].control_flags[race_control_tick] & 0x10) &&
                    CP_RC[network_racer].turbo_fuel > 0) {
                    if (CP_RC[network_racer].drunk) {
                        CP_NRC[network_racer].speed =
                            CP_RC[network_racer].max_speed * 1.5 / 30.0 +
                            CP_NRC[network_racer].speed;
                        CP_RC[network_racer].damage -= 22;
                        if (CP_RC[network_racer].damage < 0)
                            CP_RC[network_racer].damage = 0;
                        CP_RC[network_racer].turbo_active = 1;
                    } else {
                        CP_NRC[network_racer].speed +=
                            CP_RC[network_racer].max_speed * 1.3 / 30.0;
                    }
                } else {
                    CP_NRC[network_racer].speed +=
                        CP_RC[network_racer].max_speed * 0.8 / 30.0;
                }
                CP_NRC[network_racer].speed -=
                    CP_NRC[network_racer].speed / 30.0f;
                CP_NRC[network_racer].speed +=
                    CP_NRC[network_racer].speed / 50.0f;
            }
            if (network_racer == current_racer && CP_RC[network_racer].turbo_active == 1)
                ++player_turbo_ticks;
            if (network_racer == current_racer && !CP_RC[network_racer].turbo_active)
                player_turbo_ticks = 0;
    G2() G1() G4() G1() G2() G2()
    G4()
            if ((CP_NRC[network_racer].control_flags[race_control_tick] & 2) &&
                (!(CP_NRC[network_racer].control_flags[race_control_tick] & 2) ||
                 !(CP_NRC[network_racer].control_flags[race_control_tick] & 0x40))) {
                CP_NRC[network_racer].speed -=
                    (CP_RC[network_racer].max_speed / 3.0f) / 30.0;
                CP_NRC[network_racer].speed -=
                    CP_NRC[network_racer].speed / 30.0f;
                CP_NRC[network_racer].speed +=
                    CP_NRC[network_racer].speed / 50.0f;
            }
    G2() G4() G4() G1() G4() G4()
    G4()
            if ((CP_NRC[network_racer].control_flags[race_control_tick] & 0x10) &&
                CP_RC[network_racer].turbo_fuel > 0 &&
                CP_RC[network_racer].damage > 0) {
                CP_RC[network_racer].turbo_fuel -= 400;
                if (CP_RC[network_racer].turbo_fuel < 0)
                    CP_RC[network_racer].turbo_fuel = 0;
            }
    G4() G2() G4() G4() G4() G4()
    G2()
            if (!(CP_NRC[network_racer].control_flags[race_control_tick] & 0x10) &&
                CP_RC[network_racer].damage > 0) {
                CP_RC[network_racer].turbo_fuel += 20;
                if (CP_RC[network_racer].turbo_fuel > 102400)
                    CP_RC[network_racer].turbo_fuel = 102400;
            }
        }
    G4() G2() G2() G2() G4() G2()
    G1() G2() G4() G1() G2() G4()
    G4()
        if (CP_RC[network_racer].damage <= 0)
            CP_RC[network_racer].max_speed = 0.0f;
    G1() G2() G2() G1() G2() G4()
        if (!CP_NRC[network_racer].finished &&
            CP_RC[network_racer].max_speed > 0.0f) {
            CP_NRC[network_racer].slip =
                CP_NRC[network_racer].steer *
                CP_NRC[network_racer].speed *
                CP_RC[network_racer].tire_grip /
                CP_RC[network_racer].max_speed;
            if (CP_NRC[network_racer].slip < 0.0f)
                abs_slip = -CP_NRC[network_racer].slip;
            else
                abs_slip = CP_NRC[network_racer].slip;
            if (abs_slip > 20.0f)
                CP_NRC[network_racer].speed -=
                    CP_NRC[network_racer].speed / 50.0;
        } else {
            CP_NRC[network_racer].slip -=
                CP_NRC[network_racer].slip / 10.0;
        }
    G2() G2() G2() G2() G2() G2()
    G1() G1() G2() G2() G4() G2()
        if ((CP_NRC[network_racer].control_flags[race_control_tick] & 8) &&
            !CP_NRC[network_racer].col_flag_x &&
            !CP_NRC[network_racer].col_flag_y) {
            CP_NRC[network_racer].angle -= CP_NRC[network_racer].ai_turn_rate;
            car_lateral_force -=
                CP_RC[network_racer].weight /
                (90.0f / CP_NRC[network_racer].ai_turn_rate);
            car_lateral_force -=
                car_lateral_force * 2.0f * (CP_NRC[network_racer].slip / 36.0f);
            if (CP_NRC[network_racer].steer > -36.0f)
                CP_NRC[network_racer].steer -= 2.0;
        }
        if (CP_NRC[network_racer].angle < 0.0f)
            CP_NRC[network_racer].angle += 360.0f;
    G2() G2() G1() G4() G2() G1()
        if ((CP_NRC[network_racer].control_flags[race_control_tick] & 4) &&
            !CP_NRC[network_racer].col_flag_x &&
            !CP_NRC[network_racer].col_flag_y) {
            CP_NRC[network_racer].angle += CP_NRC[network_racer].ai_turn_rate;
            car_lateral_force +=
                CP_RC[network_racer].weight /
                (90.0f / CP_NRC[network_racer].ai_turn_rate);
            car_lateral_force +=
                car_lateral_force * 2.0f * (CP_NRC[network_racer].slip / 36.0f);
            if (CP_NRC[network_racer].steer < 36.0f)
                CP_NRC[network_racer].steer += 2.0;
        }
        if (CP_NRC[network_racer].angle >= 360.0f)
            CP_NRC[network_racer].angle -= 360.0f;
    G4() G2() G2() G4() G2()
        if (CP_NRC[network_racer].steer > 0.0f)
            CP_NRC[network_racer].steer -= 1.0;
        if (CP_NRC[network_racer].steer < 0.0f)
            CP_NRC[network_racer].steer += 1.0f;
    G1() G2() G4() G4() G1() G1()
    G1() G4() G2() G1()
        if (CP_RC[network_racer].damage > 0)
            CP_NRC[network_racer].angle += CP_NRC[network_racer].spin;
        if (CP_NRC[network_racer].angle < 0.0f)
            CP_NRC[network_racer].angle += 360.0f;
        if (CP_NRC[network_racer].angle >= 360.0f)
            CP_NRC[network_racer].angle -= 360.0f;
    }

    vx0 = sin((CP_NRC[network_racer].angle + 180.0f) * PI / 180.0) *
          CP_NRC[network_racer].speed;
    vy0 = cos((CP_NRC[network_racer].angle + 180.0f) * PI / 180.0) * 0.833333 *
          CP_NRC[network_racer].speed;
    car_lateral_vel_x = sin((CP_NRC[network_racer].angle + 90.0f + 180.0f) * PI / 180.0) *
                      car_lateral_force;
    car_lateral_vel_y = cos((CP_NRC[network_racer].angle + 90.0f + 180.0f) * PI / 180.0) *
                      0.833333 * car_lateral_force;
    vx2 = sin((CP_NRC[network_racer].angle - 90.0f + 180.0f) * PI / 180.0) *
          CP_NRC[network_racer].slip / 11.0;
    vy2 = cos((CP_NRC[network_racer].angle - 90.0f + 180.0f) * PI / 180.0) *
          0.833333 * CP_NRC[network_racer].slip / 11.0;

    if ((vx0 + vx2) * (vx0 + vx2) + (vy0 + vy2) * (vy0 + vy2) != 0.0f) {
        scale = (CP_NRC[network_racer].speed < 0.0f ?
                 -CP_NRC[network_racer].speed :
                 CP_NRC[network_racer].speed) /
                sqrt((vx0 + vx2) * (vx0 + vx2) + (vy0 + vy2) * (vy0 + vy2));
    } else {
        scale = 1.0f;
    }

    CP_NRC[network_racer].vel_x = scale * vx0;
    CP_NRC[network_racer].vel_x += scale * vx2;
    CP_NRC[network_racer].vel_y = scale * vy0;
    CP_NRC[network_racer].vel_y += scale * vy2;
    CP_NRC[network_racer].vel_x += car_lateral_vel_x;
    CP_NRC[network_racer].vel_y += car_lateral_vel_y;
    car_lateral_vel_x = 0.0f;
    car_lateral_vel_y = 0.0f;
    CP_NRC[network_racer].vel_x += CP_NRC[network_racer].drift_x;
    CP_NRC[network_racer].vel_y += CP_NRC[network_racer].drift_y;

    CP_NRC[network_racer].s1_x =
        sin((CP_NRC[network_racer].angle + 180.0f + 26.0f) * PI / 180.0) * 18.0 +
        CP_NRC[network_racer].vel_x;
    CP_NRC[network_racer].s1_y =
        cos((CP_NRC[network_racer].angle + 180.0f + 26.0f) * PI / 180.0) * 0.833333 * 18.0 +
        CP_NRC[network_racer].vel_y;
    CP_NRC[network_racer].s2_x =
        sin((CP_NRC[network_racer].angle + 180.0f - 26.0f) * PI / 180.0) * 18.0 +
        CP_NRC[network_racer].vel_x;
    CP_NRC[network_racer].s2_y =
        cos((CP_NRC[network_racer].angle + 180.0f - 26.0f) * PI / 180.0) * 0.833333 * 18.0 +
        CP_NRC[network_racer].vel_y;
    CP_NRC[network_racer].s3_x =
        sin((CP_NRC[network_racer].angle + 180.0f + 154.0f) * PI / 180.0) * 18.0 +
        CP_NRC[network_racer].vel_x;
    CP_NRC[network_racer].s3_y =
        cos((CP_NRC[network_racer].angle + 180.0f + 154.0f) * PI / 180.0) * 0.833333 * 18.0 +
        CP_NRC[network_racer].vel_y;
    CP_NRC[network_racer].s4_x =
        sin((CP_NRC[network_racer].angle + 180.0f - 154.0f) * PI / 180.0) * 18.0 +
        CP_NRC[network_racer].vel_x;
    CP_NRC[network_racer].s4_y =
        cos((CP_NRC[network_racer].angle + 180.0f - 154.0f) * PI / 180.0) * 0.833333 * 18.0 +
        CP_NRC[network_racer].vel_y;
    CP_NRC[network_racer].s5_x =
        sin((CP_NRC[network_racer].angle + 180.0f + 90.0f) * PI / 180.0) * 8.0 +
        CP_NRC[network_racer].vel_x;
    CP_NRC[network_racer].s5_y =
        cos((CP_NRC[network_racer].angle + 180.0f + 90.0f) * PI / 180.0) * 0.833333 * 8.0 +
        CP_NRC[network_racer].vel_y;
    CP_NRC[network_racer].s6_x =
        sin((CP_NRC[network_racer].angle + 180.0f - 90.0f) * PI / 180.0) * 8.0 +
        CP_NRC[network_racer].vel_x;
    CP_NRC[network_racer].s6_y =
        cos((CP_NRC[network_racer].angle + 180.0f - 90.0f) * PI / 180.0) * 0.833333 * 8.0 +
        CP_NRC[network_racer].vel_y;
    CP_NRC[network_racer].s7_x =
        sin((CP_NRC[network_racer].angle + 180.0f) * PI / 180.0) * 22.0 +
        CP_NRC[network_racer].vel_x;
    CP_NRC[network_racer].s7_y =
        cos((CP_NRC[network_racer].angle + 180.0f) * PI / 180.0) * 0.833333 * 22.0 +
        CP_NRC[network_racer].vel_y;

#define SAMPLE_MASK(dst, sx, sy) do { \
    idx = (int)(CP_NRC[network_racer].y + CP_NRC[network_racer].sy) * mask_width + \
          (int)(CP_NRC[network_racer].x + CP_NRC[network_racer].sx); \
    if (idx >= 0 && idx < mask_width * mask_height) \
        dst = mask_buffer[idx] & 0x0f; \
    else \
        dst = 15; \
} while (0)

    SAMPLE_MASK(m7, s7_x, s7_y);
    G4() G2() G2() G2() G2() G1()
    G2() G2() G2()
    SAMPLE_MASK(m1, s1_x, s1_y);
    G4() G4() G4() G2() G4() G4()
    G1() G1() G4() G4() G2() G2()
    SAMPLE_MASK(m2, s2_x, s2_y);
    G1() G2() G1() G4() G4() G1()
    G4() G2() G2() G1() G2() G1()
    SAMPLE_MASK(m3, s3_x, s3_y);
    G1() G1() G1() G4() G1() G2()
    G4() G4() G2() G1() G4() G1()
    G1()
    SAMPLE_MASK(m4, s4_x, s4_y);
    G1() G1() G1() G4() G4() G4()
    G2()
    SAMPLE_MASK(m5, s5_x, s5_y);
    G4() G4() G4() G2() G1() G2()
    G4() G2() G4()
    SAMPLE_MASK(m6, s6_x, s6_y);

    G2() G4() G4() G2() G2() G4()
    G1()
    CP_NRC[network_racer].animation_frame =
        (int)(CP_NRC[network_racer].angle / 3.75);
    CP_NRC[network_racer].sprite_offset =
        CP_NRC[network_racer].animation_frame * 1600 + network_racer * 153600;

    mp = mask_buffer + (int)CP_NRC[network_racer].x - 20 + (int)CP_NRC[network_racer].vel_x;
    ry = mask_width * (int)(CP_NRC[network_racer].y - 20.0f + CP_NRC[network_racer].vel_y);
    CP_NRC[network_racer].wall_hit = check_car_wall_mask(ry + mp, race_car_graphics + CP_NRC[network_racer].sprite_offset);

    if (CP_NRC[network_racer].wall_hit < 4) {
        CP_NRC[network_racer].wall_surface = CP_NRC[network_racer].wall_hit;
        CP_NRC[network_racer].hit_x = race_hit_cx - 20;
        CP_NRC[network_racer].hit_y = race_hit_cy - 20;
        if (CP_NRC[network_racer].wall_hits > 3) {
            CP_NRC[network_racer].speed = 0.0f;
            CP_NRC[network_racer].jitter_radius = 1;
            CP_NRC[network_racer].jitter_tries = 0;
            while (CP_NRC[network_racer].wall_hit < 4) {
                CP_NRC[network_racer].jitter_x =
                    (float)(rand() % (CP_NRC[network_racer].jitter_radius * 2 + 1) -
                            CP_NRC[network_racer].jitter_radius);
                CP_NRC[network_racer].jitter_y =
                    (float)(rand() % (CP_NRC[network_racer].jitter_radius * 2 + 1) -
                            CP_NRC[network_racer].jitter_radius);
                ++CP_NRC[network_racer].jitter_tries;
                if (CP_NRC[network_racer].jitter_tries % 5 == 0 &&
                    CP_NRC[network_racer].jitter_radius < 30)
                    ++CP_NRC[network_racer].jitter_radius;
                CP_NRC[network_racer].y += CP_NRC[network_racer].jitter_y;
                CP_NRC[network_racer].x += CP_NRC[network_racer].jitter_x;
                mp = mask_buffer + (int)CP_NRC[network_racer].x - 20 + (int)CP_NRC[network_racer].vel_x;
                ry = mask_width * (int)(CP_NRC[network_racer].y - 20.0f + CP_NRC[network_racer].vel_y);
                CP_NRC[network_racer].wall_hit = check_car_wall_mask(ry + mp, race_car_graphics + CP_NRC[network_racer].sprite_offset);
                if (CP_NRC[network_racer].wall_hit < 4) {
                    CP_NRC[network_racer].x -= CP_NRC[network_racer].jitter_x;
                    CP_NRC[network_racer].y -= CP_NRC[network_racer].jitter_y;
                }
            }
            CP_NRC[network_racer].wall_hit = 0;
        }
        if (CP_NRC[network_racer].wall_hits != 0 &&
            CP_NRC[network_racer].wall_hits <= 3) {
            CP_NRC[network_racer].drift_x =
                CP_NRC[network_racer].vel_x * -1.0;
            CP_NRC[network_racer].drift_y =
                CP_NRC[network_racer].vel_y * -1.0;
            CP_NRC[network_racer].speed = 0.0f;
            CP_NRC[network_racer].wall_hit = 1;
        }
        if (CP_NRC[network_racer].wall_hits == 0) {
            if ((m2 < 4 || m3 < 4) && m7 >= 4)
                CP_NRC[network_racer].angle += 20.0;
            if ((m1 < 4 || m4 < 4) && m7 >= 4)
                CP_NRC[network_racer].angle -= 20.0;
            if (CP_NRC[network_racer].angle < 0.0f)
                CP_NRC[network_racer].angle += 360.0f;
            if (CP_NRC[network_racer].angle >= 360.0f)
                CP_NRC[network_racer].angle -= 360.0f;
            CP_NRC[network_racer].speed -=
                CP_NRC[network_racer].speed * 0.125;
            CP_NRC[network_racer].wall_hit = 1;
        }
    } else {
        CP_NRC[network_racer].wall_hit = 0;
    }

    if (m1 == 4 || m2 == 4 || m3 == 4 || m4 == 4 || m5 == 4 || m6 == 4)
        CP_NRC[network_racer].speed -=
            CP_NRC[network_racer].speed / 35.0f;
    G4() G4() G1() G2() G4() G1()
    G1() G4() G1() G4() G2() G1()
    if (m2 == 5 || m3 == 5) {
        CP_NRC[network_racer].speed -=
            CP_NRC[network_racer].speed / 30.0f;
        CP_NRC[network_racer].spin += 0.2;
    }
    if (m1 == 5 || m4 == 5) {
        CP_NRC[network_racer].speed -=
            CP_NRC[network_racer].speed / 30.0f;
        CP_NRC[network_racer].spin -= 0.2;
    }
    G4() G4() G4() G2() G1()
    if (m1 == 6 || m2 == 6 || m3 == 6 || m4 == 6 || m5 == 6 || m6 == 6)
        CP_NRC[network_racer].speed -=
            CP_NRC[network_racer].speed / 9.0f;
    if (m1 == 7 || m2 == 7 || m3 == 7 || m4 == 7 || m5 == 7 || m6 == 7)
        CP_NRC[network_racer].speed -=
            CP_NRC[network_racer].speed / 20.0f;
    if (m1 == 10 || m3 == 10)
        CP_NRC[network_racer].spin -= 0.15;
    G2() G4() G2() G1()
    if (m2 == 10 || m4 == 10)
        CP_NRC[network_racer].spin += 0.15;
    if (m1 == 11 || m2 == 11 || m3 == 11 || m4 == 11 || m5 == 11 || m6 == 11)
        CP_NRC[network_racer].speed +=
            CP_NRC[network_racer].speed / 75.0f;
    if (m1 == 12 || m3 == 12)
        CP_NRC[network_racer].spin -= 0.05;
    if (m2 == 12 || m4 == 12)
        CP_NRC[network_racer].spin += 0.05;
    if (m1 == 13 || m2 == 13 || m3 == 13 || m4 == 13 || m5 == 13 || m6 == 13) {
        CP_NRC[network_racer].angle +=
            rand() * (CP_NRC[network_racer].speed * 7.0) / 65536.0;
        CP_NRC[network_racer].angle -=
            rand() * (CP_NRC[network_racer].speed * 7.0) / 65536.0;
        if (CP_NRC[network_racer].angle < 0.0f)
            CP_NRC[network_racer].angle += 360.0f;
        if (CP_NRC[network_racer].angle >= 360.0f)
            CP_NRC[network_racer].angle -= 360.0f;
        CP_NRC[network_racer].speed -=
            CP_NRC[network_racer].speed / 30.0f;
    }
    G2() G2() G1() G2() G2() G1()
    G2() G1()
    if (m1 == 14 || m2 == 14 || m3 == 14 || m4 == 14 || m5 == 14 || m6 == 14)
        CP_NRC[network_racer].speed -=
            CP_NRC[network_racer].speed / 40.0f;
    G2() G1() G2() G4() G1() G4()
    G4() G2() G1() G4()

    CP_NRC[network_racer].x += CP_NRC[network_racer].vel_x;
    CP_NRC[network_racer].y += CP_NRC[network_racer].vel_y;
    if (CP_NRC[network_racer].x > mask_width - 20)
        CP_NRC[network_racer].x = mask_width - 20;
    if (CP_NRC[network_racer].x < 20.0f)
        CP_NRC[network_racer].x = 20.0f;
    G1() G4() G1() G4() G2() G2()
    if (CP_NRC[network_racer].y > mask_height - 20)
        CP_NRC[network_racer].y = mask_height - 20;
    if (CP_NRC[network_racer].y < 20.0f)
        CP_NRC[network_racer].y = 20.0f;
    G1() G2()
    scale=1.0f;scale=1.0f;scale=1.0f;scale=1.0f;scale=1.0f;scale=1.0f;scale=1.0f;m1=0;m1=0;m1=0;m2=0;m2=0;
    m2=0;m2=0;m2=0;m3=0;m4=0;m4=0;m4=0;m4=0;m5=0;m5=0;m5=0;m5=0;m5=0;m5=0;m6=0;m6=0;m6=0;m6=0;
}

#undef CP_RC
#undef CP_NRC
#undef G4
#undef G2
#undef G1
#undef SAMPLE_MASK


#undef ABS
#include <graph.h>
#include <math.h>
#include <stdlib.h>

#include "drally.h"
#include "race.h"
#include "racerun.h"

extern int spike_damage_amount;

#define ABS(v) ((v) < 0 ? -(v) : (v))


void handle_car_collisions(void)
{
    float t2; float t1; int car; int hit_x1; int x2_start; int y2; int torque1; int hit; int hit_x2; int y1; int dx;

    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        network_race_cars[network_racer].drift_x /= 1.15;
        network_race_cars[network_racer].drift_y /= 1.15;
        network_race_cars[network_racer].spin /= 1.2;
    }

    for (network_racer = 0; network_racer < race_car_count - 1; ++network_racer) {
        float u; int hit_y1;
        for (car = network_racer + 1; car < race_car_count; ++car) {
            int dy; int x1_start; int torque2; int x1; int x1_end; int spike_hit; int x2; int hit_y2; int y1_end;
            dx = (int)(network_race_cars[car].x
                       - network_race_cars[network_racer].x);
            dy = (int)(network_race_cars[car].y
                       - network_race_cars[network_racer].y);
            if (dx < 39 && dy < 39 && dx > -39 && dy > -39) {
                int bdy1;
                if (dx >= 0) {
                    x1_end = 40;
                    x1 = dx;
                    x2 = 0;
                }
                if (dx < 0) {
                    x1_end = dx + 40;
                    x1 = 0;
                    x2 = -dx;
                }
                if (dy >= 0) {
                    y1_end = 40;
                    y1 = dy;
                    y2 = 0;
                }
                if (dy < 0) {
                    y1 = 0;
                    y1_end = dy + 40;
                    y2 = -dy;
                }
                x1_start = x1;
                hit = 0;
                x2_start = x2;
                for (; y1 < y1_end; ++y1, ++y2) {
                    for (x1 = x1_start, x2 = x2_start; x1 < x1_end; ++x1, ++x2) {
                        if (*(race_car_graphics + network_race_cars[network_racer].sprite_offset
                              + x1 + y1 * 40) > 3
                            && *(race_car_graphics + network_race_cars[car].sprite_offset
                                 + x2 + y2 * 40) > 3) {
                            hit = 1;
                            hit_x1 = x1 - 20;
                            hit_y1 = y1 - 20;
                            hit_x2 = x2 - 20;
                            hit_y2 = y2 - 20;
                        }
                    }
                }
                if (hit == 1) {
                    network_race_cars[network_racer].hit_x = hit_x1;
                    network_race_cars[network_racer].hit_y = hit_y1;
                    network_race_cars[car].hit_x = hit_x2;
                    network_race_cars[car].hit_y = hit_y2;

u = network_race_cars[network_racer].x - network_race_cars[network_racer].prev_x;
t1 = network_race_cars[car].x - network_race_cars[car].prev_x; t1 -= u;
torque1 = (int)((network_race_cars[car].y - network_race_cars[car].prev_y) * (-hit_x1) + hit_y1 * (network_race_cars[car].x - network_race_cars[car].prev_x));
t2 = network_race_cars[car].y - network_race_cars[car].prev_y; t2 -= network_race_cars[network_racer].y - network_race_cars[network_racer].prev_y;
torque2 = (int)((-hit_x2) * (network_race_cars[network_racer].y - network_race_cars[network_racer].prev_y) + hit_y2 * u);
{ int _y1; float _f1, _f2; network_race_cars[network_racer].drift_x += t1 * 0.7;
{ int _m1, _y2, _m2; unsigned char *_p1a, *_p1b, *_p2a, *_p2b; network_race_cars[network_racer].drift_y += t2 * 0.7;

                    if ((hit_x1 > 0 && network_race_cars[network_racer].vel_x > 0.0f)
                        || (hit_x1 < 0 && network_race_cars[network_racer].vel_x < 0.0f))
                        network_race_cars[network_racer].col_flag_x = 1;
                    else
                        network_race_cars[network_racer].col_flag_x = 2;

                    if ((hit_y1 > 0 && network_race_cars[network_racer].vel_y > 0.0f)
                        || (hit_y1 < 0 && network_race_cars[network_racer].vel_y < 0.0f))
                        network_race_cars[network_racer].col_flag_y = 1;
                    else
                        network_race_cars[network_racer].col_flag_y = 2;

t1 = (network_race_cars[network_racer].x - network_race_cars[network_racer].prev_x); t1 -= (_f1 = network_race_cars[car].x - network_race_cars[car].prev_x);
t2 = (network_race_cars[network_racer].y - network_race_cars[network_racer].prev_y); t2 -= (_f2 = network_race_cars[car].y - network_race_cars[car].prev_y);
network_race_cars[car].drift_x += t1 * 0.7;
network_race_cars[car].drift_y += t2 * 0.7;

                    if ((hit_x2 > 0 && network_race_cars[car].vel_x > 0.0f)
                        || (hit_x2 < 0 && network_race_cars[car].vel_x < 0.0f))
                        network_race_cars[car].col_flag_x = 1;
                    else
                        network_race_cars[car].col_flag_x = 2;

                    if ((hit_y2 > 0 && network_race_cars[car].vel_y > 0.0f)
                        || (hit_y2 < 0 && network_race_cars[car].vel_y < 0.0f))
                        network_race_cars[car].col_flag_y = 1;
                    else
                        network_race_cars[car].col_flag_y = 2;

                    if ((network_race_cars[network_racer].col_flag_x == 1 && network_race_cars[car].col_flag_x == 1)
                        || (network_race_cars[network_racer].col_flag_y == 1 && network_race_cars[car].col_flag_y == 1)) {
                        if (network_race_cars[network_racer].angle > network_race_cars[car].angle) {
                            float _a1 = network_race_cars[network_racer].angle - network_race_cars[car].angle; float _b1;
                            if (_a1 < 0) _b1 = -_a1; else { _b1 = 100.0f; _b1 = _a1; }
                            if (_b1 < 100.0f) {
                                network_race_cars[network_racer].spin -= 2.0f;
                                network_race_cars[car].spin += 2.0f;
                                goto _ang1_done;
                            }
                        }
                        network_race_cars[network_racer].spin += 2.0f;
                        network_race_cars[car].spin -= 2.0f;
                        _ang1_done:;
                        if (network_race_cars[network_racer].x >= network_race_cars[car].x) {
                            network_race_cars[network_racer].x += 0.6;
                            network_race_cars[car].x -= 0.6;
                        } else {
                            network_race_cars[network_racer].x -= 0.6;
                            network_race_cars[car].x += 0.6;
                        }
                        if (network_race_cars[network_racer].y >= network_race_cars[car].y) {
                            network_race_cars[network_racer].y += 0.6;
                            network_race_cars[car].y -= 0.6;
                        } else {
                            network_race_cars[network_racer].y -= 0.6;
                            network_race_cars[car].y += 0.6;
                        }
                    }

                    if (ABS(network_race_cars[network_racer].angle - network_race_cars[car].angle) < 315.0f) {
                        float _a3 = network_race_cars[network_racer].angle - network_race_cars[car].angle; float _b3;
                        if (_a3 < 0) _b3 = -_a3; else { _b3 = _a3; _b3 = _a3; }
                        if (_b3 > 45.0f) {
                            float _a4 = network_race_cars[network_racer].angle - network_race_cars[car].angle; float _b4;
                            if (_a4 < 0) _b4 = -_a4; else { _b4 = _a4; _b4 = _a4; }
                            if (_b4 < 135.0f) goto _spin_ok;
                            {
                                float _a5 = network_race_cars[network_racer].angle - network_race_cars[car].angle; float _b5;
                                if (_a5 < 0) _b5 = -_a5; else { _b5 = 225.0f; _b5 = _a5; }
                                if (_b5 > 225.0f) {
                                    _spin_ok:
                                    t2 = (float)(torque1 / 4);
                                    if (t2 > 3.0f) t2 = 3.0f;
                                    t1 = (float)(torque2 / 4);
                                    if (t1 > 3.0f) t1 = 3.0f;
                                    network_race_cars[network_racer].spin += t2;
                                    network_race_cars[car].spin += t1;
                                }
                            }
                        }
                    }

                    spike_hit = 0;
                    if (race_cars[network_racer].special_sprite != 0
                        && network_race_cars[car].finished == 0) { 
                        dx = (int)network_race_cars[car].x - (int)(network_race_cars[network_racer].x + network_race_cars[network_racer].bumper_x2);
                        bdy1 = (int)network_race_cars[car].y - (int)(network_race_cars[network_racer].y + network_race_cars[network_racer].bumper_y2);
                        if (ABS(dx) < 20 && ABS(bdy1) < 20 && (*((_p1b = (_p1a = race_car_graphics + network_race_cars[car].sprite_offset) + dx) + 20 + (_m1 = (_y1 = bdy1 + 20) * 40))) > 3) spike_hit = 1;
                        dx = (int)network_race_cars[car].x - (int)(network_race_cars[network_racer].x + network_race_cars[network_racer].bumper_x1);
                        x2_start = (int)network_race_cars[car].y - (int)(network_race_cars[network_racer].y + network_race_cars[network_racer].bumper_y1);
                        if (ABS(dx) < 20 && ABS(x2_start) < 20 && (*((_p2b = (_p2a = race_car_graphics + network_race_cars[car].sprite_offset) + dx) + 20 + (_m2 = (_y2 = x2_start + 20) * 40))) > 3) spike_hit = 1;
                        if (spike_hit == 1) {
                            spike_damage_amount = (int)((network_race_cars[car].drift_x * network_race_cars[car].drift_x
                                                     + network_race_cars[car].drift_y * network_race_cars[car].drift_y)
                                                    * ((0x400 - race_cars[car].armor) * 3));
                            if (spike_damage_amount > 10000)
                                spike_damage_amount = 10000;
                            race_cars[car].damage -= spike_damage_amount;
                            if (race_cars[car].damage < 0)
                                race_cars[car].damage = 0;
                            _settextposition(21, 30);
                        }
                    } } }
                }
            }
        }
    }
}


#undef ABS_F
#undef SLIP

#include <math.h>
#include <stdlib.h>
#include "drally.h"
#include "race.h"
#include "racerun.h"

void stop_mixer_channel(unsigned char channel);
void update_mixer_channel(unsigned char channel, int volume, int pitch, int pan);
#define ABS_F(v) ((v) < 0.0f ? -(v) : (v))
#define SLIP (network_race_cars[network_racer].slip)
double g2_g8(void);
#pragma aux g2_g8 = "" value [8087] modify nomemory exact [8087];
void g2_u8(double v);
#pragma aux g2_u8 = "" parm [8087] modify nomemory exact [8087];


void update_car_sounds_unused(void)
{
    int dx, dist, pitch, vol, dy; float abs_ratio, ratio;

    stop_mixer_channel(8);
    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        dx = (int)(network_race_cars[network_racer].x -
                   network_race_cars[current_racer].x);
        dy = (int)(network_race_cars[network_racer].y -
                   network_race_cars[current_racer].y);
        dist = (int)sqrt(dx * dx + dy * dy);
        if (network_racer != current_racer &&
            (network_race_cars[network_racer].wall_hit ||
             network_race_cars[network_racer].col_flag_x ||
             network_race_cars[network_racer].col_flag_y)) {
            vol = (int)(sqrt(network_race_cars[network_racer].drift_x *
                             network_race_cars[network_racer].drift_x +
                             network_race_cars[network_racer].drift_y *
                             network_race_cars[network_racer].drift_y) * 25000.0) * 128;
            vol /= dist + 128;
            if (vol > 0x10000)
                vol = 0x10000;
            if (network_race_cars[network_racer].col_flag_x ||
                network_race_cars[network_racer].col_flag_y) {
                switch (timer_get_ticks() % 3) {
                case 0:
                    play_sound_effect(7, 11, 0, vol, 0x21000, MIXER_PAN_CENTER);
                    break;
                case 1:
                    play_sound_effect(7, 13, 0, vol, 0x23000, MIXER_PAN_CENTER);
                    break;
                case 2:
                    play_sound_effect(7, 16, 0, vol, 0x23000, MIXER_PAN_CENTER);
                    break;
                }
            }
            pitch = rand() % 0x6000;
            switch (network_race_cars[network_racer].wall_surface) {
            case 0:
                switch (timer_get_ticks() % 3) {
                case 0:
                    play_sound_effect(7, 10, 0, vol, pitch + 0x22000, MIXER_PAN_CENTER);
                    break;
                case 1:
                    play_sound_effect(7, 15, 0, vol, pitch + 0x22000, MIXER_PAN_CENTER);
                    break;
                case 2:
                    play_sound_effect(7, 16, 0, vol, pitch + 0x22000, MIXER_PAN_CENTER);
                    break;
                }
                break;
            case 1:
                play_sound_effect(7, 11, 0, vol, pitch + 0x22000, MIXER_PAN_CENTER);
                break;
            case 2:
                play_sound_effect(7, 15, 0, vol, pitch + 0x22000, MIXER_PAN_CENTER);
                break;
            case 3:
                play_sound_effect(7, 16, 0, vol, pitch + 0x22000, MIXER_PAN_CENTER);
                break;
            }
        }
        if (network_racer != current_racer) {
            vol = 0;
            if (ABS_F(SLIP) > 25.0f)
                vol = (int)(ABS_F(SLIP) * 2048.0f) * 128;
            if ((network_race_cars[network_racer].speed > 0 &&
                 (network_race_cars[network_racer].control_flags[race_control_tick] & 2)) ||
                (network_race_cars[network_racer].speed > 0 &&
                 network_race_cars[network_racer].speed < 2.2 &&
                 (network_race_cars[network_racer].control_flags[race_control_tick] & 1)))
                vol = 0x10000;
            vol /= dist + 128;
            if (vol > 0x10000)
                vol = 0x10000;
            if (vol != 0 &&
                race_cars[network_racer].damage > 0 &&
                network_race_cars[network_racer].finished == 0)
                play_sound_effect(8, 37, 0, vol, 0x28000, MIXER_PAN_CENTER);
            vol = 0x800000 / (dist + 128);
            if (race_cars[network_racer].damage <= 0 ||
                network_race_cars[network_racer].finished != 0)
                stop_mixer_channel((unsigned char)(network_racer + 1));
            ratio = network_race_cars[network_racer].speed / race_cars[network_racer].max_speed;
            if (ratio < 0.0f) abs_ratio = -ratio; else abs_ratio = ratio;
            engine_sound_pitch = (int)((network_race_cars[network_racer].engine_pitch_scale * 5) * abs_ratio +
                                    (network_race_cars[network_racer].engine_pitch_base + 0x28000));
            update_mixer_channel((unsigned char)(network_racer + 1), vol, engine_sound_pitch, MIXER_PAN_CENTER);
        }
    }
    g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8()); g2_u8(g2_g8());
}


#undef ABS
#undef ROUND
#include <math.h>
#include "drally.h"
#include "racerun.h"
#include "objects.h"
#include <stdlib.h>
#include "race.h"
#include "raceblit.h"

void update_race_camera(void)
{
    prev_camera_target_lead_x = camera_target_lead_x;
    prev_camera_target_lead_y = camera_target_lead_y;
    camera_target_lead_x = sin((network_race_cars[current_racer].angle + 180.0f) * 3.14159265359 / 180.0)
        * 48.0 * network_race_cars[current_racer].speed / 3.0;
    camera_target_lead_y = cos((network_race_cars[current_racer].angle + 180.0f) * 3.14159265359 / 180.0)
        * 32.0 * network_race_cars[current_racer].speed / 3.0;
    if (prev_camera_target_lead_x != camera_target_lead_x || prev_camera_target_lead_y != camera_target_lead_y)
        camera_lead_steps = 5;
    if (camera_lead_steps > 0) {
        camera_lead_x += (camera_target_lead_x - camera_lead_x) / camera_lead_steps;
        camera_lead_y += (camera_target_lead_y - camera_lead_y) / camera_lead_steps;
        --camera_lead_steps;
    }
    camera_x = (int)network_race_cars[current_racer].x - viewport_half_width + camera_lead_x;
    camera_y = (int)network_race_cars[current_racer].y - viewport_half_height + camera_lead_y;
    if (camera_x > mask_width - viewport_width)
        camera_x = mask_width - viewport_width;
    if (camera_x < 0)
        camera_x = 0;
    if (camera_y > mask_height - viewport_height)
        camera_y = mask_height - viewport_height;
    if (camera_y < 0)
        camera_y = 0;
}

void update_track_object_visibility(void)
{
    for (track_object_index = 0; track_object_index < track_object_count;
         ++track_object_index) {
        track_objects[track_object_index].x = track_objects[track_object_index].world_x
            - camera_x - viewport_half_width;
        track_objects[track_object_index].y = track_objects[track_object_index].world_y
            - camera_y - viewport_half_height;
        track_objects[track_object_index].culled = 0;
        if (track_prefix[2] != '0') {
            if (track_objects[track_object_index].x * 256
                > viewport_half_width * 256 + track_objects[track_object_index].max_x) {
                track_objects[track_object_index].culled = 1;
            }
            if (track_objects[track_object_index].x * 256
                < track_objects[track_object_index].min_x + -viewport_half_width * 256) {
                track_objects[track_object_index].culled = 1;
            }
            if (track_objects[track_object_index].y * 256
                > viewport_half_height * 256 + track_objects[track_object_index].max_y) {
                track_objects[track_object_index].culled = 1;
            }
            if (track_objects[track_object_index].y * 256
                < track_objects[track_object_index].min_y + -viewport_half_height * 256) {
                track_objects[track_object_index].culled = 1;
            }
        }
    }
}

void draw_track_shadows(void)
{
    for (track_vertex_index = 0; track_vertex_index < shadow_triangle_count;
         ++track_vertex_index) {
        shadow_x[2] = shadow_vertex_x[shadow_tri_v2[track_vertex_index]] - camera_x;
        shadow_x[1] = shadow_vertex_x[shadow_tri_v1[track_vertex_index]] - camera_x;
        shadow_x[0] = shadow_vertex_x[shadow_tri_v0[track_vertex_index]] - camera_x;
        shadow_y[2] = shadow_vertex_y[shadow_tri_v2[track_vertex_index]] - camera_y;
        shadow_y[1] = shadow_vertex_y[shadow_tri_v1[track_vertex_index]] - camera_y;
        shadow_y[0] = shadow_vertex_y[shadow_tri_v0[track_vertex_index]] - camera_y;
        if ((abs(shadow_x[2] - viewport_half_width) < viewport_half_width
             || abs(shadow_x[1] - viewport_half_width) < viewport_half_width
             || abs(shadow_x[0] - viewport_half_width) < viewport_half_width)
            && (abs(shadow_y[2] - viewport_half_height) < viewport_half_height
                || abs(shadow_y[1] - viewport_half_height) < viewport_half_height
                || abs(shadow_y[0] - viewport_half_height) < viewport_half_height)) {
            draw_shadow_triangle(shadow_color_table,
                                 shadow_y[0], shadow_x[0] + hud_panel_width,
                                 shadow_y[1], shadow_x[1] + hud_panel_width,
                                 shadow_y[2], shadow_x[2] + hud_panel_width);
        }
    }
}

#define CAR network_race_cars[network_racer]
#define SHADOW_POINT(degrees, radius) \
    CAR.screen_y + (int)(cos((CAR.angle + (degrees) + 180) * 3.14159265359 / 180.0) * 0.833333 * (radius)), \
    CAR.screen_x + (int)(sin((CAR.angle + (degrees) + 180) * 3.14159265359 / 180.0) * (radius))
#define DRAW_CAR_SHADOW() \
    draw_shadow_triangle(track_lit_table, SHADOW_POINT(-10, 40.0), SHADOW_POINT(10, 40.0), \
                         CAR.screen_y, CAR.screen_x); \
    draw_shadow_triangle(track_lit_table, SHADOW_POINT(10, 40.0), SHADOW_POINT(18, 36.0), \
                         CAR.screen_y, CAR.screen_x); \
    draw_shadow_triangle(track_lit_table, SHADOW_POINT(-18, 36.0), SHADOW_POINT(-10, 40.0), \
                         CAR.screen_y, CAR.screen_x)
#define DRAW_CAR_BURN() \
    draw_burn_sprite(CAR.screen_x, CAR.screen_y, CAR.burn_frame << 8); \
    if (timer_get_ticks() >= CAR.burn_ticks + 3) { \
        if (++CAR.burn_frame > 7) \
            CAR.burn_frame = 0; \
        CAR.burn_ticks = timer_get_ticks(); \
    }

void draw_race_cars(void)
{
    network_racer = current_racer;
    if (camera_lead_x + CAR.x < viewport_half_width)
        CAR.screen_x = CAR.x;
    if (camera_lead_x + CAR.x > mask_width - viewport_half_width)
        CAR.screen_x = CAR.x - (mask_width - viewport_width);
    if (CAR.x + camera_lead_x >= viewport_half_width
        && CAR.x + camera_lead_x <= mask_width - viewport_half_width)
        CAR.screen_x = viewport_half_width - camera_lead_x;
    CAR.screen_x += hud_panel_width;
    if (camera_lead_y + CAR.y < viewport_half_height)
        CAR.screen_y = CAR.y;
    if (camera_lead_y + CAR.y > mask_height - viewport_half_height)
        CAR.screen_y = CAR.y - (mask_height - viewport_height);
    if (CAR.y + camera_lead_y >= viewport_half_height
        && CAR.y + camera_lead_y <= mask_height - viewport_half_height)
        CAR.screen_y = viewport_half_height - camera_lead_y;
    if (race_cars[network_racer].damage > 0 && CAR.finished == 0) {
        DRAW_CAR_SHADOW();
    }
    for (network_racer = 0; network_racer < race_car_count; network_racer++) {
        if (network_racer != current_racer) {
            CAR.screen_x = CAR.x - camera_x + hud_panel_width;
            CAR.screen_y = CAR.y - camera_y;
            if (CAR.screen_x > hud_panel_width - 40 && CAR.screen_x < 360
                && CAR.screen_y > -40 && CAR.screen_y < viewport_height + 40
                && race_cars[network_racer].damage > 0 && CAR.finished == 0) {
                DRAW_CAR_SHADOW();
            }
        }
    }
    network_racer = current_racer;
    draw_race_car_sprite(CAR.screen_x, CAR.screen_y, CAR.sprite_offset);
    if (race_cars[network_racer].damage <= 0) {
        DRAW_CAR_BURN();
    }
    for (network_racer = 0; network_racer < race_car_count; network_racer++) {
        if (network_racer != current_racer) {
            if (CAR.screen_x > hud_panel_width - 20 && CAR.screen_x < 340
                && CAR.screen_y > -20 && CAR.screen_y < viewport_height + 20)
                draw_race_car_sprite(CAR.screen_x, CAR.screen_y, CAR.sprite_offset);
            if (CAR.screen_x > hud_panel_width - 8 && CAR.screen_x < 328
                && CAR.screen_y > -8 && CAR.screen_y < viewport_height + 8
                && race_cars[network_racer].damage <= 0) {
                DRAW_CAR_BURN();
            }
        }
    }
}

extern int multiplayer_enabled;
extern int shot_origin_x;
extern int shot_origin_y;
extern int shot_screen_x;
extern int shot_screen_y;
extern int shot_hit_x;
extern int shot_hit_y;

#define ABS(v) ((v) < 0 ? -(v) : (v))
#define ROUND(e) ((e) - (int)(e) >= 0.5 ? (int)((e) + 1.0) : (int)(e))

void fire_race_car_weapon(void)
{
    int car, step_x, distance_x, distance_y, volume, dy, ox, oy, ry, obs;

    if (race_cars[network_racer].damage > 0
        && network_race_cars[network_racer].finished == 0
        && race_elapsed_ticks > 430
        && (network_race_cars[network_racer].control_flags[race_control_tick] & 0x20)
        && race_cars[network_racer].board_variant != 0
        && race_cars[network_racer].ammo > 0) {
        int dist, step_y;

        network_race_cars[network_racer].flame_pending = 1;
        ox = ROUND(sin((race_cars[network_racer].flame_x[race_cars[network_racer].flame_index]
                        + network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0)
                   * race_cars[network_racer].flame_y[race_cars[network_racer].flame_index]);
        oy = ROUND(cos((race_cars[network_racer].flame_x[race_cars[network_racer].flame_index]
                        + network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0)
                   * 0.833333 * race_cars[network_racer].flame_y[race_cars[network_racer].flame_index]);
        shot_origin_x = (int)(network_race_cars[network_racer].x + -4.0f + ox);
        shot_origin_y = (int)(network_race_cars[network_racer].y + -4.0f + oy);
        shot_screen_x = network_race_cars[network_racer].screen_x - 4 + ox;
        shot_screen_y = network_race_cars[network_racer].screen_y - 4 + oy;
        if (network_racer == current_racer) {
            play_sound_effect(9, (unsigned char)(rand() % 2 + 19), 0, 0x9000, 0x21000, MIXER_PAN_CENTER);
        } else {
            distance_x = (int)(network_race_cars[network_racer].x
                               - network_race_cars[current_racer].x);
            distance_y = (int)(network_race_cars[network_racer].y
                               - network_race_cars[current_racer].y);
            volume = 0x9000 - 75 * (int)sqrt(distance_x * distance_x + distance_y * distance_y);
            if (volume > 0x1000)
                play_sound_effect(10, (unsigned char)(rand() % 2 + 19), 0, volume, 0x21000, MIXER_PAN_CENTER);
        }
        step_x = ROUND(sin((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 256.0);
        step_y = ROUND(cos((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 0.833333 * 256.0);
        step_x += rand() % 6 - 3;
        step_y += rand() % 6 - 3;
        for (dist = 0; dist < 130; dist += 5) {
            int px, dx, mx, py, rx, my;

            rx = (dist * step_x + 128) >> 8;
            ry = (dist * step_y + 128) >> 8;
            for (car = 0; car < race_car_count; ++car) {
                if (car != network_racer) {
                    dx = (int)network_race_cars[car].x
                         - (rx + (int)network_race_cars[network_racer].x + ox);
                    dy = (int)network_race_cars[car].y
                         - (ry + (int)network_race_cars[network_racer].y + oy);
                    if (ABS(dx) < 20 && ABS(dy) < 20
                        && *(race_car_graphics + network_race_cars[car].sprite_offset
                             + dx + 20 + (dy + 20) * 40) > 3) {
                        dist = 130;
                        if (network_race_cars[car].finished == 0)
                            race_cars[car].damage -= ((0x400 - race_cars[car].armor)
                                * model_damage_factors[race_cars[network_racer].model]);
                        if (race_cars[car].damage < 0)
                            race_cars[car].damage = 0;
                        shot_hit_x = shot_origin_x + rx;
                        shot_hit_y = shot_origin_y + ry;
                        network_race_cars[network_racer].shot_frame =
                            race_cars[network_racer].flame_types[race_cars[network_racer].flame_index] * 3 + 1;
                    }
                }
            }
            mx = rx + ox + (int)network_race_cars[network_racer].x;
            my = ry + oy + (int)network_race_cars[network_racer].y;
            if (my >= 0 && my < mask_height && mx >= 0 && mx < mask_width
                && (*(mask_buffer + mx + my * mask_width) & 0xf) < 4) {
                dist = 130;
                shot_hit_x = shot_origin_x + rx;
                shot_hit_y = shot_origin_y + ry;
                network_race_cars[network_racer].shot_frame =
                    race_cars[network_racer].flame_types[race_cars[network_racer].flame_index] * 3 + 1;
            }
            if (!multiplayer_enabled) {
                for (obs = rand() % 5; obs < 20; obs += 5) {
                    if (track_obstacles[obs].splatted == 0) {
                        px = rx + (int)network_race_cars[network_racer].x + ox
                             - (track_obstacles[obs].x + 8);
                        py = ry + (int)network_race_cars[network_racer].y + oy
                             - (track_obstacles[obs].y + 8);
                        if (ABS(px) < 3 && ABS(py) < 3) {
                            track_obstacles[obs].splatted = 1;
                            track_obstacles[obs].anim_frame = 0;
                            if (network_racer == current_racer) {
                                play_sound_effect(3, (unsigned char)(rand() % 3 + 7), 0, 0x9000, 0x50000, MIXER_PAN_CENTER);
                            } else {
                                distance_x = (int)(network_race_cars[network_racer].x
                                                   - network_race_cars[current_racer].x);
                                distance_y = (int)(network_race_cars[network_racer].y
                                                   - network_race_cars[current_racer].y);
                                volume = 0x10000 - 75 * (int)sqrt(distance_x * distance_x + distance_y * distance_y);
                                if (volume > 0x1000)
                                    play_sound_effect(3, (unsigned char)(rand() % 3 + 7), 0, volume, 0x50000, MIXER_PAN_CENTER);
                            }
                        }
                    }
                }
            }
        }
        race_cars[network_racer].ammo -= 260;
        if (race_cars[network_racer].ammo < 0)
            race_cars[network_racer].ammo = 0;
        network_race_cars[network_racer].shot_x = shot_hit_x;
        network_race_cars[network_racer].shot_y = shot_hit_y;
        network_race_cars[network_racer].flame_x = shot_origin_x;
        network_race_cars[network_racer].flame_y = shot_origin_y;
    }
}

void draw_car_flame(void)
{
    int x, y, row, column;

    if (network_race_cars[network_racer].flame_pending) {
        x = network_race_cars[network_racer].flame_x - camera_x + hud_panel_width;
        y = network_race_cars[network_racer].flame_y - camera_y;
        if (x >= 0 && x + 8 < 320 && y >= 0 && y + 8 < 200) {
            for (row = 0; row < 8; ++row) {
                for (column = 0; column < 8; ++column) {
                    if (*(flame_graphics[race_cars[network_racer].flame_types[
                        race_cars[network_racer].flame_index]]
                        + column + row * 8
                        + network_race_cars[network_racer].animation_frame / 2 * 64)) {
                        *(race_frame_buffer + x + column + (y + row) * 512 + 96) =
                            *(flame_graphics[race_cars[network_racer].flame_types[
                                race_cars[network_racer].flame_index]]
                                + column + row * 8
                                + network_race_cars[network_racer].animation_frame / 2 * 64);
                    }
                }
            }
        }
        network_race_cars[network_racer].flame_pending = 0;
    }
    ++race_cars[network_racer].flame_index;
    if (race_cars[network_racer].flame_index > race_cars[network_racer].flame_frame_count - 1) {
        race_cars[network_racer].flame_index = 0;
    }
}

#define SHOT_TEMP_STEP2(e)  (((e) ^ 3) + 5)
#define SHOT_TEMP_STEP8(e)  SHOT_TEMP_STEP2(SHOT_TEMP_STEP2(SHOT_TEMP_STEP2(SHOT_TEMP_STEP2(e))))
#define SHOT_TEMP_STEP32(e) SHOT_TEMP_STEP8(SHOT_TEMP_STEP8(SHOT_TEMP_STEP8(SHOT_TEMP_STEP8(e))))

void draw_car_shots(void)
{
    int y_2, column_3, row_2, y_3, column_2, row, row_3, frame, x;

    if (network_race_cars[network_racer].shot_frame_3 > 0) {
        x = network_race_cars[network_racer].shot_x_3 - camera_x + hud_panel_width;
        y_3 = network_race_cars[network_racer].shot_y_3 - camera_y;
        if (x >= 0 && x + 8 < 320 && y_3 >= 0 && y_3 + 8 < 200) {
            frame = (network_race_cars[network_racer].shot_frame_3 - 1) * 64;
            for (row_3 = 0; row_3 < 8; ++row_3) {
                for (column_3 = 0; column_3 < 8; ++column_3)
                    if (*(shot_graphics + frame + column_3 + row_3 * 8))
                        *(race_frame_buffer + x + column_3 + (y_3 + row_3) * 512 + 96)
                            = *(shot_graphics + frame + column_3 + row_3 * 8);
                column_2 = (y_3 + row_3) * 512;
            }
            ++frame;
        }
        network_race_cars[network_racer].shot_frame_3 = 0;
    }
    if (network_race_cars[network_racer].shot_frame_2 > 0) {
        x = network_race_cars[network_racer].shot_x_2 - camera_x + hud_panel_width;
        y_2 = network_race_cars[network_racer].shot_y_2 - camera_y;
        network_race_cars[network_racer].shot_x_3 = network_race_cars[network_racer].shot_x_2;
        network_race_cars[network_racer].shot_y_3 = network_race_cars[network_racer].shot_y_2;
        if (x >= 0 && x + 8 < 320 && y_2 >= 0 && y_2 + 8 < 200) {
            frame = (network_race_cars[network_racer].shot_frame_2 - 1) * 64;
            for (row_2 = 0; row_2 < 8; ++row_2) {
                for (column_2 = 0; column_2 < 8; ++column_2)
                    if (*(shot_graphics + frame + column_2 + row_2 * 8))
                        *(race_frame_buffer + x + column_2 + (y_2 + row_2) * 512 + 96)
                            = *(shot_graphics + frame + column_2 + row_2 * 8);
            }
            x += SHOT_TEMP_STEP32(SHOT_TEMP_STEP32(SHOT_TEMP_STEP32(SHOT_TEMP_STEP32(SHOT_TEMP_STEP8(x)))));
        }
        network_race_cars[network_racer].shot_frame_3 = network_race_cars[network_racer].shot_frame_2 + 1;
        network_race_cars[network_racer].shot_frame_2 = 0;
    }
    if (network_race_cars[network_racer].shot_frame > 0) {
        int y;

        x = network_race_cars[network_racer].shot_x - camera_x + hud_panel_width;
        y = network_race_cars[network_racer].shot_y - camera_y;
        network_race_cars[network_racer].shot_x_2 = network_race_cars[network_racer].shot_x;
        network_race_cars[network_racer].shot_y_2 = network_race_cars[network_racer].shot_y;
        if (x >= 0 && x + 8 < 320 && y >= 0 && y + 8 < 200) {
            int column;

            row_3 = (network_race_cars[network_racer].shot_frame - 1) * 64;
            for (row = 0; row < 8; ++row) {
                for (column = 0; column < 8; ++column)
                    if (*(shot_graphics + row_3 + column + row * 8))
                        *(race_frame_buffer + x + column + (y + row) * 512 + 96)
                            = *(shot_graphics + row_3 + column + row * 8);
            }
            x += row_3;
            ++row_3;
        }
        network_race_cars[network_racer].shot_frame_2 = network_race_cars[network_racer].shot_frame + 1;
        network_race_cars[network_racer].shot_frame = 0;
    }
}

void draw_car_smoke(void)
{
    int index, row, column, x, y, frame;

    for (index = 0; index < 15; ++index) {
        if (network_race_cars[network_racer].smoke_frame[index] > 0) {
            x = network_race_cars[network_racer].smoke_x[index]
                - camera_x + hud_panel_width;
            y = network_race_cars[network_racer].smoke_y[index] - camera_y;
            if (x >= 4 && x + 4 < 320 && y >= 4 && y + 4 < 200) {
                if (network_race_cars[network_racer].smoke_frame[index] > 0
                    && network_race_cars[network_racer].smoke_frame[index] <= 4)
                    frame = 0;
                if (network_race_cars[network_racer].smoke_frame[index] > 4
                    && network_race_cars[network_racer].smoke_frame[index] <= 8)
                    frame = 64;
                if (network_race_cars[network_racer].smoke_frame[index] > 8
                    && network_race_cars[network_racer].smoke_frame[index] <= 12)
                    frame = 128;
                for (row = 0; row < 8; ++row)
                    for (column = 0; column < 8; ++column)
                        if (*(smoke_graphics + frame + column + row * 8))
                            *(race_frame_buffer + x + column + (y + row - 4) * 512 + 92)
                                = *(smoke_graphics + frame + column + row * 8);
            }
            network_race_cars[network_racer].smoke_frame[index] += overlay_slide_step;
            if (network_race_cars[network_racer].smoke_frame[index] >= 13)
                network_race_cars[network_racer].smoke_frame[index] = 0;
        }
        if (network_race_cars[network_racer].smoke_frame_2[index] > 0) {
            x = network_race_cars[network_racer].smoke_x_2[index]
                - camera_x + hud_panel_width;
            y = network_race_cars[network_racer].smoke_y_2[index] - camera_y;
            if (x >= 4 && x + 4 < 320 && y >= 4 && y + 4 < 200) {
                if (network_race_cars[network_racer].smoke_frame_2[index] > 0
                    && network_race_cars[network_racer].smoke_frame_2[index] <= 4)
                    frame = 0;
                if (network_race_cars[network_racer].smoke_frame_2[index] > 4
                    && network_race_cars[network_racer].smoke_frame_2[index] <= 8)
                    frame = 64;
                if (network_race_cars[network_racer].smoke_frame_2[index] > 8
                    && network_race_cars[network_racer].smoke_frame_2[index] <= 12)
                    frame = 128;
                for (row = 0; row < 8; ++row)
                    for (column = 0; column < 8; ++column)
                        if (*(smoke_graphics + frame + column + row * 8))
                            *(race_frame_buffer + x + column + (y + row - 4) * 512 + 92)
                                = *(smoke_graphics + frame + column + row * 8);
            }
            network_race_cars[network_racer].smoke_frame_2[index] += overlay_slide_step;
            if (network_race_cars[network_racer].smoke_frame_2[index] >= 13)
                network_race_cars[network_racer].smoke_frame_2[index] = 0;
        }
    }
}

extern int rocket_frame;

void draw_car_rocket(void)
{
    int x;
    int dy;
    int row;

    if (race_cars[network_racer].turbo_active == 1
        && race_cars[network_racer].turbo_fuel > 0
        && race_cars[network_racer].drunk) {
        int y;
        int column;
        int dx;

        dx = sin((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * (race_cars[network_racer].weight * -2.3) - (int)(sin((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * (race_cars[network_racer].weight * -2.3)) >= 0.5 ? (int)(sin((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * (race_cars[network_racer].weight * -2.3) + 1.0) : (int)(sin((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * (race_cars[network_racer].weight * -2.3));
        dy = cos((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 0.833333 * (race_cars[network_racer].weight * -2.3) - (int)(cos((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 0.833333 * (race_cars[network_racer].weight * -2.3)) >= 0.5 ? (int)(cos((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 0.833333 * (race_cars[network_racer].weight * -2.3) + 1.0) : (int)(cos((network_race_cars[network_racer].angle + 180.0f) * 3.14159265359 / 180.0) * 0.833333 * (race_cars[network_racer].weight * -2.3));
        x = network_race_cars[network_racer].screen_x - 8 + dx;
        y = network_race_cars[network_racer].screen_y - 8 + dy;
        if (x >= 0 && x + 16 < 320 && y >= 0 && y + 16 < 200) {
            int frame;

            frame = network_race_cars[network_racer].animation_frame / 4 * 256;
            for (row = 0; row < 16; ++row)
                for (column = 0; column < 16; ++column)
                    if (*(rocket_graphics[rocket_frame] + column + row * 16 + frame))
                        *(race_frame_buffer + x + column + (y + row) * 512 + 96)
                            = *(rocket_graphics[rocket_frame] + column + row * 16 + frame);
            if (timer_get_ticks() >= network_race_cars[network_racer].burn_ticks + 4) {
                ++rocket_frame;
                if (rocket_frame > 1)
                    rocket_frame = 0;
                network_race_cars[network_racer].burn_ticks = timer_get_ticks();
            }
        }
    }
    race_cars[network_racer].turbo_active = 0;
}


#undef ABS
unsigned char rm_g1(void);
#pragma aux rm_g1 = "" value [al] modify nomemory exact [al];
void rm_u1(unsigned char v);
#pragma aux rm_u1 = "" parm [al] modify nomemory exact [al];
unsigned short rm_g2(void);
#pragma aux rm_g2 = "" value [ax] modify nomemory exact [ax];
void rm_u2(unsigned short v);
#pragma aux rm_u2 = "" parm [ax] modify nomemory exact [ax];
int rm_g4(void);
#pragma aux rm_g4 = "" value [eax] modify nomemory exact [eax];
void rm_u4(int v);
#pragma aux rm_u4 = "" parm [eax] modify nomemory exact [eax];
void rm_cb(void);
#pragma aux rm_cb = "" parm nomemory [] modify nomemory exact [ebx];
unsigned char *rm_pcx(unsigned char *v);
#pragma aux rm_pcx = "" parm nomemory [ecx] value [ecx] modify nomemory exact [];
#include <math.h>
#include <stdlib.h>
#include "drally.h"
#include "race.h"
#include "racerun.h"

#define ABS(v) ((v) < 0 ? -(v) : (v))

void update_race_mines(void)
{
    int volume, y, x, distance_y, i, found, distance_x, dx, column, dy, row;

    if (network_race_cars[network_racer].mine_ticks > 0)
        network_race_cars[network_racer].mine_ticks--;
    if (race_cars[network_racer].damage > 0
        && network_race_cars[network_racer].finished == 0
        && (network_race_cars[network_racer].control_flags[race_control_tick] & 0x40)
        && race_cars[network_racer].side_bomb_count > 0
        && race_elapsed_ticks > 430
        && network_race_cars[network_racer].mine_ticks == 0
        && (!(network_race_cars[network_racer].control_flags[race_control_tick] & 2)
            || !(network_race_cars[network_racer].control_flags[race_control_tick] & 0x40))) {
        network_race_cars[network_racer].mine_ticks = 50;
        x = network_race_cars[network_racer].x - 4 + (sin(network_race_cars[network_racer].angle * 3.14159265359 / 180.0) * 2.3 * race_cars[network_racer].weight - (int)(sin(network_race_cars[network_racer].angle * 3.14159265359 / 180.0) * 2.3 * race_cars[network_racer].weight) >= 0.5 ? (int)(sin(network_race_cars[network_racer].angle * 3.14159265359 / 180.0) * 2.3 * race_cars[network_racer].weight + 1.0) : (int)(sin(network_race_cars[network_racer].angle * 3.14159265359 / 180.0) * 2.3 * race_cars[network_racer].weight));
        y = network_race_cars[network_racer].y - 4 + (cos(network_race_cars[network_racer].angle * 3.14159265359 / 180.0) * 0.833333 * 2.3 * race_cars[network_racer].weight - (int)(cos(network_race_cars[network_racer].angle * 3.14159265359 / 180.0) * 0.833333 * 2.3 * race_cars[network_racer].weight) >= 0.5 ? (int)(cos(network_race_cars[network_racer].angle * 3.14159265359 / 180.0) * 0.833333 * 2.3 * race_cars[network_racer].weight + 1.0) : (int)(cos(network_race_cars[network_racer].angle * 3.14159265359 / 180.0) * 0.833333 * 2.3 * race_cars[network_racer].weight));
        found = 0;
        for (i = 0; i < active_effect_count; i++)
            if (ABS(race_effects[i].x - (x + 4)) < 8 && ABS(race_effects[i].y - (y + 4)) < 8)
                found = 1;
        if (found == 0) {
            if (network_racer == current_racer)
                play_sound_effect(4, 18, 0, 0x9000, 0x21000, MIXER_PAN_CENTER);
            else {
                distance_x = (int)(network_race_cars[network_racer].x -
                                   network_race_cars[current_racer].x);
                distance_y = (int)(network_race_cars[network_racer].y -
                                   network_race_cars[current_racer].y);
                volume = 0x10000 - 75 * (int)sqrt(distance_x * distance_x + distance_y * distance_y);
                if (volume > 0x1000)
                    play_sound_effect(4, 18, 0, volume, 0x21000, MIXER_PAN_CENTER);
            }
            race_effects[active_effect_count].x = x + 4;
            race_effects[active_effect_count].y = y + 4;
            active_effect_count++;
            for (row = 0; row < 8; row++)
                for (column = 0; column < 8; column++)
                    if (*(mine_graphics + column + row * 8))
                        *(track_image + column + x + (y + row) * mask_width)
                            = *(mine_graphics + column + row * 8);
            race_cars[network_racer].side_bomb_count--;
        }
    }
    for (i = 0; i < active_effect_count; i++) {
        dx = (int)network_race_cars[network_racer].x - race_effects[i].x;
        dy = (int)network_race_cars[network_racer].y - race_effects[i].y;
        if (ABS(dx) < 20 && ABS(dy) < 20 &&
                *(race_car_graphics + (network_race_cars[network_racer].sprite_offset | (rm_cb(), 0)) + dx + 20 + (dy + 20) * 40) > 3
                && race_effects[i].frame == -1) {
            for (row = 0; row < 16; row++)
                for (column = 0; column < 16; column++)
                    if (*(explosion_graphics + 5 * 256 + column + row * 16))
                        *(rm_pcx(track_image + race_effects[i].x + column) - 8 + (race_effects[i].y + row - 8) * mask_width)
                            = *(explosion_graphics + 5 * 256 + column + row * 16);
            race_effects[i].frame = 0;
            if (network_race_cars[network_racer].finished == 0)
                race_cars[network_racer].damage -= (0x400 - race_cars[network_racer].armor) * 20;
            if (race_cars[network_racer].damage < 0)
                race_cars[network_racer].damage = 0;
            network_race_cars[network_racer].drift_x += (rand() % 3 - 1) * 0.5;
            network_race_cars[network_racer].drift_y += (rand() % 3 - 1) * 0.5;
            network_race_cars[network_racer].x += rand() % 11 - 5;
            network_race_cars[network_racer].y += rand() % 11 - 5;
            network_race_cars[network_racer].spin = rand() % 22 - 10;
            network_race_cars[network_racer].speed -= (float)(network_race_cars[network_racer].speed * 1.7);
            if (network_racer == current_racer)
                play_sound_effect(4, 23, 0, 0x9000, 0x21000, MIXER_PAN_CENTER);
            else {
                distance_x = (int)(network_race_cars[network_racer].x -
                                   network_race_cars[current_racer].x);
                distance_y = (int)(network_race_cars[network_racer].y -
                                   network_race_cars[current_racer].y);
                volume = 0x10000 - 75 * (int)sqrt(distance_x * distance_x + distance_y * distance_y);
                if (volume > 0x1000)
                    play_sound_effect(4, 23, 0, volume, 0x21000, MIXER_PAN_CENTER);
            }
        }
    }
    rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u4(rm_g4()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u2(rm_g2()); rm_u1(rm_g1()); rm_u4(rm_g4()); rm_u2(rm_g2());
}
void update_race_effects(void)
{
    int index;
    int row;
    int column;
    int next;
    int x;
    int y;

    for (index = 0; index < active_effect_count; ++index) {
        if (race_effects[index].frame == -1)
            continue;
        x = race_effects[index].x - camera_x + hud_panel_width;
        y = race_effects[index].y - camera_y;
        if (x >= 8 && x + 8 < 320 && y >= 8 && y + 8 < 200
                && race_effects[index].frame != 5) {
            for (row = 0; row < 16; ++row)
                for (column = 0; column < 16; ++column)
                    if (*(explosion_graphics + column + row * 16 + race_effects[index].frame * 256))
                        *(race_frame_buffer + column + x + (y - 8 + row) * 512 + 88) =
                            *(explosion_graphics + column + row * 16 + race_effects[index].frame * 256);
        }
        if (timer_get_ticks() >= race_effects[index].age + 5) {
            ++race_effects[index].frame;
            race_effects[index].age = timer_get_ticks();
        }
        if (race_effects[index].frame > 5) {
            race_effects[index].frame = -1;
            /* The original compaction leaves each slot's timestamp in place. */
            for (next = index; next < active_effect_count - 1; ++next) {
                race_effects[next].frame = race_effects[next + 1].frame;
                race_effects[next].x = race_effects[next + 1].x;
                race_effects[next].y = race_effects[next + 1].y;
            }
            --index;
            --active_effect_count;
        }
    }
    rm_u4(rm_g4());
}


#undef ABS
#undef U4
#include <stdlib.h>
#include <string.h>
#include "drally.h"
#include "racerun.h"
#include "race.h"
#include <math.h>
#include "soundcfg.h"
#include "objects.h"


void update_pickup_labels(void)
{
    char label[8], number[8];
    int index, y, x;

    for (index = 0; index < 15; ++index) {
        if (race_pickups[index].label_ticks > 0 && race_states[0].money_pickup_value > 0) {
            x = race_pickups[index].x - camera_x + hud_panel_width;
            y = race_pickups[index].y - 10 + (race_pickups[index].label_ticks >> 3)
                - camera_y;
            if (x >= -18 && x < 320 && y >= 0 && y + 6 < 200) {
                switch (race_pickups[index].kind) {
                case 1:
                case 2:
                    break;
                case 3:
                    itoa(race_states[0].money_pickup_value, number, 10);
                    strcpy(label, "$");
                    strcat(label, number);
                    draw_small_text(y * 512 + 96 + x, label);
                    break;
                case 4:
                    break;
                case 5:
                case 8:
                    itoa(race_pickups[index].value, number, 10);
                    strcat(number, "%");
                    draw_small_text(y * 512 + 96 + x, number);
                    break;
                case 6:
                    break;
                case 7:
                    itoa(race_states[0].money_pickup_value * 10, number, 10);
                    strcpy(label, "$");
                    strcat(label, number);
                    draw_small_text(y * 512 + 96 + x, label);
                    break;
                }
            }
            race_pickups[index].label_ticks -= overlay_slide_step;
        }
    }
}

extern int pickup_spawn_cooldown;
extern int race_winner_finished;
extern int overlay_slide_step;
unsigned pk_gen_u4(void);
#pragma aux pk_gen_u4 = "" parm nomemory [] value [ecx] modify nomemory exact [ecx];
void pk_use_u4(unsigned x);
#pragma aux pk_use_u4 = "" parm nomemory [ecx] modify nomemory exact [ecx];
double pk_gen_u8(void);
#pragma aux pk_gen_u8 = "" parm nomemory [] value [8087] modify nomemory exact [8087];
void pk_use_u8(double x);
#pragma aux pk_use_u8 = "" parm nomemory [8087] modify nomemory exact [8087];
void update_race_pickups(void)
{
    unsigned char used[12];
    int index;
    int attempt;
    int edge;
    int column;
    int row;
    int count;
    int roll;
    int slot;
    int visible;
    if (pickup_spawn_cooldown > 0)
        pickup_spawn_cooldown -= overlay_slide_step;
    else
        pickup_spawn_cooldown = 0;
    for (index = 0; index < 12; ++index)
        if (race_pickups[index].frame < 2000 && race_pickups[index].active_kind)
            race_pickups[index].frame += overlay_slide_step;
    if (!pickup_spawn_cooldown && !race_winner_finished) {
        count = 0;
        for (index = 0; index < 12; ++index)
            if (race_pickups[index].active_kind > 0)
                ++count;
        for (index = 0; index < 12; ++index)
            used[index] = 0;
        for (attempt = 0; attempt < 12; ++attempt) {
            do
                slot = rand() % 12;
            while (used[slot] == 1);
            used[slot] = 1;
            if (race_pickups[slot].respawn_ticks > 0)
                race_pickups[slot].respawn_ticks -= overlay_slide_step;
            else
                race_pickups[slot].respawn_ticks = 0;
            if (!race_pickups[slot].active_kind && race_pickups[slot].x > 0 &&
                !race_pickups[slot].respawn_ticks && count < 4) {
                roll = rand() % 100;
                if (race_cars[current_racer].board_variant) {
                    if (roll >= 0 && roll < 30)
                        race_pickups[slot].active_kind = 1;
                    if (roll >= 30 && roll < 65)
                        race_pickups[slot].active_kind = 2;
                    if (roll >= 65 && roll < 80)
                        race_pickups[slot].active_kind = 3;
                    if (roll >= 80 && roll < 85)
                        race_pickups[slot].active_kind = 4;
                    if (roll >= 85 && roll < 100)
                        race_pickups[slot].active_kind = 5;
                } else {
                    if (roll >= 0 && roll < 45)
                        race_pickups[slot].active_kind = 2;
                    if (roll >= 45 && roll < 80)
                        race_pickups[slot].active_kind = 3;
                    if (roll >= 80 && roll < 90)
                        race_pickups[slot].active_kind = 4;
                    if (roll >= 90 && roll < 100)
                        race_pickups[slot].active_kind = 5;
                }
                race_pickups[slot].frame = 0;
                ++count;
                for (row = 0; row < 16; ++row)
                    memcpy(race_pickups[slot].background + row * 16,
                           track_image + race_pickups[slot].x - 8
                               + (race_pickups[slot].y + row - 8) * mask_width, 16);
                for (row = 0; row < 16; ++row)
                    for (column = 0; column < 16; ++column)
                        if (*(obstacle_graphics + race_pickups[slot].active_kind * 256 + column + row * 16 - 256))
                            *(track_image + column + race_pickups[slot].x + (race_pickups[slot].y - 8 + row) * mask_width - 8) = *(obstacle_graphics + race_pickups[slot].active_kind * 256 + column + row * 16 - 256);
            }
        }
    }
    pk_use_u4(pk_gen_u4());
    for (index = 0; index < 12; ++index) {
        visible = 0;
        for (edge = 2000; edge >= 1540; edge -= 20)
            if (race_pickups[index].frame > edge - 10 && race_pickups[index].frame < edge)
                visible = 1;
        if (visible)
            for (slot = 0; slot < 16; ++slot)
                for (column = 0; column < 16; ++column)
                    if (*(obstacle_graphics + race_pickups[index].active_kind * 256 + column + slot * 16 - 256))
                            *(track_image + column + race_pickups[index].x + (slot + race_pickups[index].y - 8) * mask_width - 8) = *(obstacle_graphics + race_pickups[index].active_kind * 256 + column + slot * 16 - 256);
        visible = 0;
        for (edge = 1990; edge >= 1530; edge -= 20)
            if (race_pickups[index].frame > edge - 10 && race_pickups[index].frame < edge)
                visible = 1;
        if (visible)
            for (row = 0; row < 16; ++row)
                memcpy(track_image + race_pickups[index].x - 8
                           + (race_pickups[index].y + row - 8) * mask_width,
                       race_pickups[index].background + row * 16, 16);
        pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8()); pk_use_u8(pk_gen_u8());
        if (race_pickups[index].frame >= 2000) {
            for (row = 0; row < 16; ++row)
                memcpy(track_image + race_pickups[index].x - 8
                           + (race_pickups[index].y + row - 8) * mask_width,
                       race_pickups[index].background + row * 16, 16);
            race_pickups[index].frame = 0;
            race_pickups[index].active_kind = 0;
            pickup_spawn_cooldown = 280;
            race_pickups[index].respawn_ticks = rand() % 200 + 300;
        }
    }
}

extern int secret_pickup_spawned;
int pk_gen_eax(void);
#pragma aux pk_gen_eax = "" parm nomemory [] value [eax] modify exact [eax];
void pk_sink_eax(int v);
#pragma aux pk_sink_eax = "" parm nomemory [eax] modify exact [eax];
void collect_race_pickups(void)
{
    int dx;
    int index;
    int x;
    int y;
    int distance_x;
    int dy;
    int distance;
    int volume;
    int row;
    int distance_y;
    unsigned char *mask;
    for (index = 0; index < 16; ++index) {
        x = network_race_cars[network_racer].x;
        dx = x - race_pickups[index].x;
        y = network_race_cars[network_racer].y;
        dy = y - race_pickups[index].y;
        if ((dx < 0 ? -dx : dx) < 17 && (dy < 0 ? -dy : dy) < 17) {
            mask = race_car_graphics + network_race_cars[network_racer].sprite_offset + dx;
            if (mask[(dy + 18) * 40 + 18] > 3 || mask[(dy + 18) * 40 + 22] > 3
                || mask[(dy + 22) * 40 + 18] > 3 || mask[(dy + 22) * 40 + 22] > 3) {
                if (race_pickups[index].active_kind > 0) {
                    if (network_racer == current_racer) {
                        play_sound_effect(4, 18, 0, 0x9000, 0x21000, MIXER_PAN_CENTER);
                    } else {
                        distance_x = network_race_cars[network_racer].x
                           - network_race_cars[current_racer].x;
                        distance_y = network_race_cars[network_racer].y
                           - network_race_cars[current_racer].y;
                        x = distance_x * distance_x + distance_y * distance_y;
                        x = sqrt(x);
                        volume = 0x9000 - x * 75;
                        if (volume > 0x1000)
                            play_sound_effect(10, 18, 0, volume, 0x21000, MIXER_PAN_CENTER);
                    }
                    for (row = 0; row < 16; ++row)
                        memcpy(track_image + race_pickups[index].x - 8
                                   + (race_pickups[index].y + row - 8) * mask_width,
                               race_pickups[index].background + row * 16, 16);
                    pk_sink_eax(pk_gen_eax()); pk_sink_eax(pk_gen_eax()); pk_sink_eax(pk_gen_eax());
                    switch (race_pickups[index].active_kind) {
                    case 1:
                        race_cars[network_racer].ammo += 0x7800;
                        if (race_cars[network_racer].ammo > 0x19000)
                            race_cars[network_racer].ammo = 0x19000;
                        break;
                    case 2:
                        race_cars[network_racer].turbo_fuel += 0x3c00;
                        if (race_cars[network_racer].turbo_fuel > 0x19000)
                            race_cars[network_racer].turbo_fuel = 0x19000;
                        break;
                    case 3:
                        ++race_cars[network_racer].money_pickups;
                        break;
                    case 4:
                        network_race_cars[network_racer].drug_ticks = 560;
                        if (network_racer == current_racer)
                            play_sound_effect(2, 6, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
                        break;
                    case 5:
                        race_pickups[index].value = rand() % 4 + 2;
                        race_cars[network_racer].damage += race_pickups[index].value << 10;
                        if (race_cars[network_racer].damage > 0x19000)
                            race_cars[network_racer].damage = 0x19000;
                        break;
                    case 6:
                        if (network_racer == current_racer)
                            secret_pickup_spawned = 1;
                        break;
                    case 7:
                        race_cars[network_racer].money_pickups += 10;
                        break;
                    case 8:
                        race_pickups[index].value = 20;
                        race_cars[network_racer].damage += race_pickups[index].value << 10;
                        if (race_cars[network_racer].damage > 0x19000)
                            race_cars[network_racer].damage = 0x19000;
                        break;
                    }
                    race_pickups[index].label_ticks = 140;
                    race_pickups[index].kind = race_pickups[index].active_kind;
                    race_pickups[index].active_kind = 0;
                    pickup_spawn_cooldown = 240;
                    race_pickups[index].respawn_ticks = rand() % 150 + 200;
                    race_pickups[index].frame = 0;
                }
            }
        }
    }
}


#define ABS(v) ((v) < 0 ? -(v) : (v))

void check_track_obstacle_hits(void)
{
    int i, x, y, dx, dy, volume;

    for (i = 0; i < 20; i++) {
        if (track_obstacles[i].splatted == 0) {
            dx = (int)network_race_cars[network_racer].x - (track_obstacles[i].x + 8);
            dy = (int)network_race_cars[network_racer].y - (track_obstacles[i].y + 8);
            if (ABS(dx) < 20 && ABS(dy) < 20 &&
                    *(race_car_graphics + network_race_cars[network_racer].sprite_offset + dx + 20 + (dy + 20) * 40) > 3) {
                track_obstacles[i].anim_frame = 0;
                track_obstacles[i].splatted = 1;
                if (network_race_cars[network_racer].finished == 0)
                    race_cars[network_racer].damage -= (0x400 - race_cars[network_racer].armor) * 3;
                if (race_cars[network_racer].damage < 0)
                    race_cars[network_racer].damage = 0;
                network_race_cars[network_racer].x += rand() % 7 - 3;
                network_race_cars[network_racer].y += rand() % 7 - 3;
                network_race_cars[network_racer].spin = rand() % 10 - 5;
                network_race_cars[network_racer].speed -= (float)(network_race_cars[network_racer].speed * 1.1);
                network_race_cars[network_racer].spin_ticks = 45;
                if (network_racer == current_racer)
                    play_sound_effect(3, (unsigned char)(rand() % 3 + 7), 0, 0x9000, 0x50000, MIXER_PAN_CENTER);
                else {
                    x = (int)(network_race_cars[network_racer].x -
                              network_race_cars[current_racer].x);
                    y = (int)(network_race_cars[network_racer].y -
                              network_race_cars[current_racer].y);
                    volume = 0x10000 - 75 * (int)sqrt(x * x + y * y);
                    if (volume > 0x1000)
                        play_sound_effect(3, (unsigned char)(rand() % 3 + 7), 0, volume, 0x50000, MIXER_PAN_CENTER);
                }
            }
        }
    }
}

#ifdef __WATCOMC__
void blit_obstacle_16(unsigned char *dst, const unsigned char *src, unsigned rows);
#pragma aux blit_obstacle_16 = \
    "row:" \
    "mov ch,16" \
    "col:" \
    "mov al,[ebx]" \
    "or al,al" \
    "jz skip" \
    "mov [edi],al" \
    "skip:" \
    "inc ebx" \
    "inc edi" \
    "dec ch" \
    "jnz col" \
    "add edi,496" \
    "dec cl" \
    "jnz row" \
    parm [edi] [ebx] [ecx] modify [eax ebx ecx edi];
#else
static void blit_obstacle_16(unsigned char *dst, const unsigned char *src, unsigned rows)
{
    unsigned char r = (unsigned char)rows;
    do {
        int col;
        for (col = 0; col < 16; col++) {
            unsigned char pixel = *src++;
            if (pixel != 0)
                *dst = pixel;
            dst++;
        }
        dst += 496;
    } while (--r != 0);
}
#endif

const unsigned char *pk_p_eax(const unsigned char *p);
#pragma aux pk_p_eax = "" parm nomemory [eax] value [eax] modify nomemory exact [];
const unsigned char *pk_p_edi(const unsigned char *p);
#pragma aux pk_p_edi = "" parm nomemory [edi] value [edi] modify nomemory exact [];
unsigned char *pk_d_eax(unsigned char *p);
#pragma aux pk_d_eax = "" parm nomemory [eax] value [eax] modify nomemory exact [];
int pk_to_eax(int v);
#pragma aux pk_to_eax = "" parm nomemory [eax] value [eax] modify nomemory exact [];
unsigned pk_obj_gen_u4(void);
#pragma aux pk_obj_gen_u4 = "" value [ecx] modify exact [ecx];
void pk_obj_use_u4(unsigned x);
#pragma aux pk_obj_use_u4 = "" parm nomemory [ecx] modify exact [ecx];
#define U4() pk_obj_use_u4(pk_obj_gen_u4())

void draw_track_obstacles(void)
{
    int i, x, y, skip, rows;
    unsigned char *dst;
    const unsigned char *src;

    for (i = 0; i < 20; ++i) {
        if (track_obstacles[i].splatted == 0) {
            if (timer_get_ticks() >= (unsigned)(track_obstacles[i].anim_tick + 5)) {
                if (track_obstacles[i].anim_dir == 0) {
                    if (track_obstacles[i].anim_frame < 2)
                        track_obstacles[i].anim_frame++;
                    else
                        track_obstacles[i].anim_dir = 1;
                } else if (track_obstacles[i].anim_dir == 1) {
                    if (track_obstacles[i].anim_frame > 0)
                        track_obstacles[i].anim_frame--;
                    else
                        track_obstacles[i].anim_dir = 0;
                }
                track_obstacles[i].anim_tick = timer_get_ticks();
            }
            if (reverse_track == 0) {
                if ((int)network_race_cars[current_racer].x < track_obstacles[i].x &&
                    (int)network_race_cars[current_racer].y < track_obstacles[i].y)
                    track_obstacles[i].kind = 2;
                if ((int)network_race_cars[current_racer].x > track_obstacles[i].x &&
                    (int)network_race_cars[current_racer].y < track_obstacles[i].y)
                    track_obstacles[i].kind = 3;
                if ((int)network_race_cars[current_racer].x < track_obstacles[i].x &&
                    (int)network_race_cars[current_racer].y > track_obstacles[i].y)
                    track_obstacles[i].kind = 1;
                if ((int)network_race_cars[current_racer].x > track_obstacles[i].x &&
                    (int)network_race_cars[current_racer].y > track_obstacles[i].y)
                    track_obstacles[i].kind = 0;
            } else {
                if ((int)network_race_cars[current_racer].x < track_obstacles[i].x &&
                    (int)network_race_cars[current_racer].y < track_obstacles[i].y)
                    track_obstacles[i].kind = 0;
                if ((int)network_race_cars[current_racer].x > track_obstacles[i].x &&
                    (int)network_race_cars[current_racer].y < track_obstacles[i].y)
                    track_obstacles[i].kind = 1;
                if ((int)network_race_cars[current_racer].x < track_obstacles[i].x &&
                    (int)network_race_cars[current_racer].y > track_obstacles[i].y)
                    track_obstacles[i].kind = 3;
                if ((int)network_race_cars[current_racer].x > track_obstacles[i].x &&
                    (int)network_race_cars[current_racer].y > track_obstacles[i].y)
                    track_obstacles[i].kind = 2;
            }
        } else {
            if (timer_get_ticks() >= (unsigned)(track_obstacles[i].anim_tick + 5) &&
                track_obstacles[i].anim_frame < 7) {
                track_obstacles[i].anim_frame++;
                track_obstacles[i].anim_tick = timer_get_ticks();
            }
        }
    }
    for (i = 0; i < 20; ++i) {
        x = track_obstacles[i].x;
        y = track_obstacles[i].y;
        if (x > camera_x - 16 &&
            x < camera_x + 320 &&
            y > camera_y - 16 &&
            y < camera_y + 200 &&
            x != 0 && y != 0) {
            x = x - camera_x + hud_panel_width;
            y = y - camera_y;
            skip = 0;
            if (y < 0) {
                skip = -y;
                y = 0;
            }
            U4(); U4();
            if (y > 183) {
                rows = 200 - y;
                if (track_obstacles[i].splatted == 0) {
                    src = pedestrian_graphics + track_obstacles[i].sprite_type * 3072 +
                          track_obstacles[i].kind * 768 + track_obstacles[i].anim_frame * 256;
                    dst = race_frame_buffer + 96 + (200 - rows) * 512 + x;
                    blit_obstacle_16(dst, src, rows);
                } else {
                    src = splat_graphics[track_obstacles[i].x % 2] + track_obstacles[i].anim_frame * 256;
                    dst = race_frame_buffer + 96 + (200 - rows) * 512 + x;
                    blit_obstacle_16(dst, src, rows);
                }
            } else {
                rows = 16 - skip;
                if (track_obstacles[i].splatted == 0) {
                    src = pk_p_edi(pk_p_eax(pedestrian_graphics + track_obstacles[i].sprite_type * 3072 +
                                      track_obstacles[i].kind * 768 +
                                      pk_to_eax(track_obstacles[i].anim_frame) * 256) + skip * 16);
                    dst = pk_d_eax(race_frame_buffer + 96 + y * 512 + x);
                    blit_obstacle_16(dst, src, rows);
                } else {
                    src = (splat_graphics[track_obstacles[i].x % 2] + track_obstacles[i].anim_frame * 256) + skip * 16;
                    dst = race_frame_buffer + 96 + y * 512 + x;
                    blit_obstacle_16(dst, src, rows);
                }
            }
        }
    }
}

void project_track_object(void)
{
    for (track_vertex_index = 0;
         track_vertex_index < track_objects[track_object_index].vertex_count;
         ++track_vertex_index) {
        track_objects[track_object_index].projected_x[track_vertex_index] =
            (((track_objects[track_object_index].projected_x[track_vertex_index] * 256
               / track_objects[track_object_index].vertex_depth[track_vertex_index]) + 128)
             >> 8) + viewport_half_width;
        track_objects[track_object_index].projected_y[track_vertex_index] =
            (((track_objects[track_object_index].projected_y[track_vertex_index] * 256
               / track_objects[track_object_index].vertex_depth[track_vertex_index]) + 128)
             >> 8) + viewport_half_height;
    }
}

void prepare_track_object_order(void)
{
    for (track_object_index = 0; track_object_index < track_object_count;
         ++track_object_index) {
        track_objects[track_object_index].distance_squared =
            track_objects[track_object_index].x * track_objects[track_object_index].x
            + track_objects[track_object_index].y * track_objects[track_object_index].y;
        track_objects[track_object_index].render_order = track_object_index;
    }
    sort_track_objects(0, track_object_count - 1);
}


#include "objects.h"

void sort_track_objects(int first, int last)
{
    int left = first, right = last;
    int pivot = track_objects[(first + last) / 2].distance_squared;
    int swap;

    do {
        while (track_objects[left].distance_squared < pivot)
            ++left;
        while (pivot < track_objects[right].distance_squared)
            --right;
        if (left <= right) {
            swap = track_objects[left].distance_squared;
            track_objects[left].distance_squared = track_objects[right].distance_squared;
            track_objects[right].distance_squared = swap;
            swap = track_objects[left].render_order;
            track_objects[left].render_order = track_objects[right].render_order;
            track_objects[right].render_order = swap;
            ++left;
            --right;
        }
    } while (left < right);
    if (first < right)
        sort_track_objects(first, right);
    if (left < last)
        sort_track_objects(left, last);
}

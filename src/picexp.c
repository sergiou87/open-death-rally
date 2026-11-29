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
void show_picture_explosion(int auto_exit)
{
    int done;
    int count;
    int offset;
    int source;
    int i;
    int pressed;
    int saved_f1;
    int heights[204];
    use_u1(gen_u1()); use_u1(gen_u1()); use_u1(gen_u1()); use_u1(gen_u1()); use_u1(gen_u1()); use_u1(gen_u1());
    saved_f1 = 0;
    particle_source_x = 0;
    particle_source_y = 0;
    particle_launch_index = 0;
    particle_spawn_progress = 0;
    particle_frame_buffer = allocate_memory(64000);
    particle_background = allocate_memory(64000);
    memset(particle_frame_buffer, 0, 64000);
    for (source = 0, offset = 0; offset < 64000; offset += 320, source += 512)
        memcpy(particle_background + offset, race_frame_buffer + 96 + source, 320);
    for (i = 0; i < 969; ++i) {
        sprite_particles[i].x = 0;
        sprite_particles[i].y = 0;
        sprite_particles[i].y_velocity = 0;
        sprite_particles[i].x_velocity = 0;
        sprite_particles[i].phase = 100;
    }
    for (i = 0; i < 100; ++i)
        particle_launch_x[i] = rand() % 316;
    copy_dwords(particle_frame_buffer, particle_background, 16000);
    copy_dwords(VGA_FRAMEBUFFER, particle_frame_buffer, SCREEN_DWORDS);
    stop_mixer_channel(5);
    play_sound_effect(5, 17, 0, MIXER_FULL_VOLUME, 0x28000, MIXER_PAN_CENTER);
    for (i = 0; i < 256; ++i)
        keyboard_state[i] = 0;
    pressed = 0;
    done = 0;
    particle_settled_count = 0;
    do {
        if (particle_settled_count >= 968 && !done) {
            stop_mixer_channel(5);
            done = 1;
        }
        poll_joystick_keys();
        if (keyboard_state[KEY_ENTER] || keyboard_state[KEY_KP_ENTER] ||
            keyboard_state[KEY_Y] || keyboard_state[KEY_N])
            pressed = 1;
        if (keyboard_state[KEY_F1]) {
            pressed = 1;
            saved_f1 = 1;
        }
        if (race_quit_state == -1 && keyboard_state[KEY_Y] == 1)
            race_quit_state = 1;
        race_frame_ticks = 0;
        pending_race_ticks = race_frame_ticks;
        wait_for_tick();
        copy_dwords((void *)0xa5000, particle_frame_buffer + 0x5000, 0x2a80);
        copy_dwords(particle_frame_buffer + 0x5000, particle_background + 0x5000, 0x2a80);
        update_picture_particles();
        particle_step_count = race_frame_ticks;
        if (particle_step_count < 1)
            particle_step_count = 1;
        if (particle_settled_count >= 968 && auto_exit)
            pressed = 1;
    } while (!pressed);
    for (i = 0; i < 256; ++i)
        keyboard_state[i] = 0;
    stop_mixer_channel(5);
    for (i = 0; i < 102; ++i)
        heights[i] = -(i / 25);
    for (i = 102; i < 204; ++i)
        heights[i] = heights[204 - i];
    {
        int h = hold_ebx();
        particle_source_y = 0;
        count = 0;
        particle_gravity = 0x3333;
        drop_ebx(h);
        particle_source_x = 0;
    }
    for (i = 0; i < 969; ++i) {
        if (sprite_particles[i].phase != 100)
            ++count;
        sprite_particles[i].y_velocity = (heights[particle_source_x] + rand() % 3) << 16;
        sprite_particles[i].x_velocity = (rand() % 4 - 2) << 16;
        copy_particle_rows(&sprite_particles[i].pixels[0][0],
                           message_overlay_buffer + particle_source_y * 204 + particle_source_x, 4, 204);
        particle_source_y += 4;
        if (particle_source_y == 76) {
            particle_source_y = 0;
            particle_source_x += 4;
        }
    }
    play_sound_effect(5, 21, 0, MIXER_FULL_VOLUME, 0x28000, MIXER_PAN_CENTER);
    for (;;) {
        race_frame_ticks = 0;
        pending_race_ticks = race_frame_ticks;
        wait_for_tick();
        copy_dwords(VGA_FRAMEBUFFER, particle_frame_buffer, SCREEN_DWORDS);
        copy_dwords(particle_frame_buffer, particle_background, 16000);
        if (update_sprite_particles() >= count)
            break;
        particle_step_count = race_frame_ticks;
        if (particle_step_count < 1)
            particle_step_count = 1;
    }
    stop_mixer_channel(5);
    copy_dwords(VGA_FRAMEBUFFER, particle_background, SCREEN_DWORDS);
    free_memory(particle_frame_buffer);
    free_memory(particle_background);
    race_frame_ticks = 0;
    pending_race_ticks = race_frame_ticks;
    race_total_ticks = 0;
    race_total_ticks = next_network_send_tick;
    last_overlay_tick = race_total_ticks;
    if (saved_f1)
        keyboard_state[KEY_F1] = 1;
}
int consume_network_marker(unsigned char value)
{
    int peer, block, index, matches;
    if (multiplayer_enabled) {
        poll_network_input();
        for (peer = 0; peer < race_car_count; ++peer) {
            for (block = 0; block < 10; ++block) {
                matches = 0;
                for (index = 0; index < 10; ++index) {
                    if (incoming_rings[peer]->data[
                            (incoming_rings[peer]->write_index - (block * 10 + index)) & 4095] == value)
                        ++matches;
                }
                if (matches == 9) {
                    for (index = 0; index < 10; ++index)
                        incoming_rings[peer]->data[
                            (incoming_rings[peer]->write_index - (block * 10 + index)) & 4095] = 0;
                    return 1;
                }
            }
        }
    }
    return 0;
}
void repeat_network_byte(unsigned char value)
{
    int index;
    if (multiplayer_enabled) {
        for (index = 0; index < 10; ++index) {
            outgoing_ring->data[outgoing_ring->write_index & 4095] = value;
            ++outgoing_ring->write_index;
        }
        flush_network_output();
    }
}
extern volatile int race_network_sync_active;
#pragma aux gen_u1 = "" value [al] modify exact [al];
#pragma aux use_u1 = "" parm nomemory [al] modify exact [al];
int to_ecx(int v);
#pragma aux to_ecx = "" parm nomemory [ecx] value [ecx] modify nomemory exact [];
int to_esi(int v);
#pragma aux to_esi = "" parm nomemory [esi] value [esi] modify nomemory exact [];
int to_ebx(int v);
#pragma aux to_ebx = "" parm nomemory [ebx] value [ebx] modify nomemory exact [];
void clob_3(void);
#pragma aux clob_3 = "" parm nomemory [] modify nomemory exact [eax ebx edx];
double gen_u8(void);
#pragma aux gen_u8 = "" value [8087] modify exact [8087];
void use_u8(double x);
#pragma aux use_u8 = "" parm nomemory [8087] modify exact [8087];
int to_edi(int v);
#pragma aux to_edi = "" parm nomemory [edi] value [edi] modify nomemory exact [];
void bar0(void);
#pragma aux bar0 = "" parm nomemory [] modify nomemory exact [];
void run_picture_explosion(int mode)
{
    int done;
    int offset;
    int count;
    int source;
    int j;
    int i;
    int pressed;
    int heights[204];
    race_network_sync_active = 0;
    particle_source_x = 0;
    particle_source_y = 0;
    particle_launch_index = 0;
    particle_spawn_progress = 0;
    particle_frame_buffer = allocate_memory(64000);
    particle_background = allocate_memory(64000);
    memset(particle_frame_buffer, 0, 64000);
    for (source = 0, offset = 0; offset < 64000; offset += 320, source += 512)
        memcpy(particle_background + offset, race_frame_buffer + 96 + source, 320);
    for (i = 0; i < 969; ++i) {
        sprite_particles[i].x = 0;
        sprite_particles[i].y = 0;
        sprite_particles[i].y_velocity = 0;
        sprite_particles[i].x_velocity = 0;
        sprite_particles[i].phase = 100;
    }
    { int m316 = to_esi(316); for (i = 0; i < 100; ++i) particle_launch_x[i] = rand() % m316; }
    copy_dwords(particle_frame_buffer, particle_background, 16000);
    copy_dwords(VGA_FRAMEBUFFER, particle_frame_buffer, SCREEN_DWORDS);
    stop_mixer_channel(5);
    play_sound_effect(5, 17, 0, MIXER_FULL_VOLUME, 0x28000, MIXER_PAN_CENTER);
    for (j = 0; j < 256; ++j)
        keyboard_state[j] = 0;
    pressed = 0;
    particle_settled_count = 0;
    done = 0;
    do {
        if (particle_settled_count >= 968) {
            if (!done) {
                stop_mixer_channel(5);
                done = 1;
            }
            if (mode == 0)
                poll_joystick_keys();
            if (mode == 0)
                for (i = 0; i < 256; ++i)
                    pressed += keyboard_state[i];
            if (mode == 1 && consume_network_marker(99))
                pressed = mode;
            if (mode == 1 && consume_network_marker(98)) {
                pressed = mode;
                race_quit_state = mode;
            }
            if (mode == 0 && race_quit_state == -1 && keyboard_state[KEY_Y] == 1)
                race_quit_state = 1;
        }
        j = (race_quit_state != 1) + 98;
        if (mode == 0 && pressed)
            repeat_network_byte(j);
        race_frame_ticks = to_edi(0);
        pending_race_ticks = race_frame_ticks;
        wait_for_tick();
        copy_dwords((void *)0xa5000, particle_frame_buffer + 0x5000, 0x2a80);
        copy_dwords(particle_frame_buffer + 0x5000, particle_background + 0x5000, 0x2a80);
        update_picture_particles();
        particle_step_count = race_frame_ticks;
        if (particle_step_count < 1)
            particle_step_count = 1;
    } while (!pressed);
    for (i = 0; i < 256; ++i)
        keyboard_state[i] = 0;
    stop_mixer_channel(5);
    use_u1(gen_u1());
    { int d25 = to_esi(25); for (i = 0; i < 102; ++i) heights[i] = -(i / d25); }
    for (i = 102; i < 204; ++i)
        heights[i] = heights[204 - i];
    {
        int z = to_ecx(0);
        int g = 0x3333;
        clob_3();
        particle_source_y = z;
        count = z;
        particle_gravity = g;
        bar0();
        particle_source_x = z;
    }
    for (i = 0; i < 969; ++i) {
        if (sprite_particles[i].phase != 100)
            ++count;
        { int sx = to_ebx(particle_source_x); sprite_particles[i].y_velocity = (heights[sx] + rand() % to_esi(3)) << 16; }
        sprite_particles[i].x_velocity = (rand() % to_esi(4) - 2) << 16;
        copy_particle_rows(&sprite_particles[i].pixels[0][0],
                           message_overlay_buffer + particle_source_y * 204 + particle_source_x, 4, 204);
        particle_source_y += 4;
        if (particle_source_y == 76) {
            particle_source_y = 0;
            particle_source_x += 4;
        }
    }
    play_sound_effect(5, 21, 0, MIXER_FULL_VOLUME, 0x28000, MIXER_PAN_CENTER);
    for (;;) {
        race_frame_ticks = 0;
        pending_race_ticks = race_frame_ticks;
        wait_for_tick();
        copy_dwords(VGA_FRAMEBUFFER, particle_frame_buffer, SCREEN_DWORDS);
        copy_dwords(particle_frame_buffer, particle_background, 16000);
        if (update_sprite_particles() >= count)
            break;
        particle_step_count = race_frame_ticks;
        if (particle_step_count < 1)
            particle_step_count = 1;
    }
    stop_mixer_channel(5);
    copy_dwords(VGA_FRAMEBUFFER, particle_background, SCREEN_DWORDS);
    free_memory(particle_frame_buffer);
    free_memory(particle_background);
    race_frame_ticks = 0;
    pending_race_ticks = race_frame_ticks;
    race_total_ticks = 0;
    race_total_ticks = next_network_send_tick;
    last_overlay_tick = race_total_ticks;
    race_frame_ticks = 0;
    clear_race_network_buffers();
    race_network_sync_active = 1;
    use_u8(gen_u8());
}

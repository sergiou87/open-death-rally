#include <stdlib.h>

#include "drally.h"
#include "objects.h"
#include "race.h"
#include "racerun.h"
#include "raceblit.h"

unsigned objdraw_gen_u4(void);
void objdraw_use_u4(unsigned x);
#pragma aux objdraw_gen_u4 = "" parm nomemory [] value [eax] modify nomemory exact [eax];
#pragma aux objdraw_use_u4 = "" parm nomemory [eax] modify nomemory exact [eax];
int objdraw_to_eax(int v);
#pragma aux objdraw_to_eax = "" parm nomemory [eax] value [eax] modify nomemory exact [eax];
int objdraw_to_edx(int v);
#pragma aux objdraw_to_edx = "" parm nomemory [edx] value [edx] modify nomemory exact [edx];
int objdraw_to_ecx(int v);
#pragma aux objdraw_to_ecx = "" parm nomemory [ecx] value [ecx] modify nomemory exact [ecx];
int objdraw_to_ecx_c3(int v);
#pragma aux objdraw_to_ecx_c3 = "" parm nomemory [ecx] value [ecx] modify nomemory exact [ecx esi];
void objdraw_clob_ecx(void);
#pragma aux objdraw_clob_ecx = "" parm nomemory [] modify nomemory exact [ecx];
#define U4() objdraw_use_u4(objdraw_gen_u4())


void draw_track_objects(void)
{
    int c1, c2, c3;

    for (track_render_index = track_object_count - 1; track_render_index >= 0; --track_render_index) {
        track_object_index = track_objects[track_render_index].render_order;
        if (track_objects[track_object_index].culled == 1)
            continue;
        for (track_vertex_index = 0;
             track_vertex_index < track_objects[track_object_index].vertex_count;
             ++track_vertex_index) {
            track_objects[track_object_index].projected_x[track_vertex_index] =
                (track_objects[track_object_index].x << 8)
                + track_objects[track_object_index].vertex_x[track_vertex_index];
            track_objects[track_object_index].projected_y[track_vertex_index] =
                (track_objects[track_object_index].y << 8)
                + track_objects[track_object_index].vertex_y[track_vertex_index];
        }
        project_track_object();
        for (track_vertex_index = 0;
             track_vertex_index < track_objects[track_object_index].polygon_count;
             ++track_vertex_index) {
            shadow_x[2] = track_objects[track_object_index].projected_x[
                track_objects[track_object_index].poly_v0[track_vertex_index]];
            shadow_x[1] = track_objects[track_object_index].projected_x[
                track_objects[track_object_index].poly_v1[track_vertex_index]];
            shadow_x[0] = track_objects[track_object_index].projected_x[
                track_objects[track_object_index].poly_v2[track_vertex_index]];
            shadow_y[2] = track_objects[track_object_index].projected_y[
                track_objects[track_object_index].poly_v0[track_vertex_index]];
            shadow_y[1] = track_objects[track_object_index].projected_y[
                track_objects[track_object_index].poly_v1[track_vertex_index]];
            shadow_y[0] = track_objects[track_object_index].projected_y[
                track_objects[track_object_index].poly_v2[track_vertex_index]];
            if ((shadow_x[1] - shadow_x[2]) * (shadow_y[0] - shadow_y[2])
                - objdraw_to_edx(shadow_x[0] - shadow_x[2])
                    * objdraw_to_eax(shadow_y[1] - shadow_y[2]) <= 0
                && (abs(shadow_x[2] - viewport_half_width) < viewport_half_width
                    || abs(shadow_x[1] - viewport_half_width) < viewport_half_width
                    || abs(shadow_x[0] - viewport_half_width) < viewport_half_width)
                && (abs(shadow_y[2] - viewport_half_height) < viewport_half_height
                    || abs(shadow_y[1] - viewport_half_height) < viewport_half_height
                    || abs(shadow_y[0] - viewport_half_height) < viewport_half_height)) {
                switch (track_objects[track_object_index].poly_color[track_vertex_index]) {
                case 128:
                    { int _t = ((track_objects[track_object_index].vertex_y[
                              track_objects[track_object_index].poly_v0[track_vertex_index]] * 75)
                         >> (((100 - track_objects[track_object_index].vertex_x[
                              track_objects[track_object_index].poly_v0[track_vertex_index]]) >> 8) * 54 + 8)); c1 = (_t < 0 ? -_t : _t) & 7; }
                    { int _t = ((track_objects[track_object_index].vertex_y[
                              track_objects[track_object_index].poly_v1[track_vertex_index]] * 75)
                         >> (((objdraw_to_ecx(100) - track_objects[track_object_index].vertex_x[
                              track_objects[track_object_index].poly_v1[track_vertex_index]]) >> 8) * 54 + 8)); c2 = (_t < 0 ? -_t : _t) & 7; }
                    { int _t = ((track_objects[track_object_index].vertex_y[
                              track_objects[track_object_index].poly_v2[track_vertex_index]] * 75)
                         >> ((((objdraw_clob_ecx(), objdraw_to_ecx_c3(100)) - track_objects[track_object_index].vertex_x[
                              track_objects[track_object_index].poly_v2[track_vertex_index]]) >> 8) * 54 + 8)); c3 = (_t < 0 ? -_t : _t) & 7; }
                    c3 += 109;
                    draw_shaded_triangle(
                        c3, shadow_y[0], shadow_x[0] + hud_panel_width,
                        c2 + 109, shadow_y[1], shadow_x[1] + hud_panel_width,
                        c1 + 109, shadow_y[2], shadow_x[2] + hud_panel_width);
                    break;
                case 138:
                    c1 = track_vertex_shades[track_object_index][
                        track_objects[track_object_index].poly_v0[track_vertex_index]] + 108;
                    c2 = track_vertex_shades[track_object_index][
                        track_objects[track_object_index].poly_v1[track_vertex_index]] + 108;
                    c3 = track_vertex_shades[track_object_index][
                        track_objects[track_object_index].poly_v2[track_vertex_index]] + 108;
                    draw_shaded_triangle(
                        c3, shadow_y[0], shadow_x[0] + hud_panel_width,
                        c2, shadow_y[1], shadow_x[1] + hud_panel_width,
                        c1, shadow_y[2], shadow_x[2] + hud_panel_width);
                    break;
                case 129:
                    draw_shadow_triangle(track_shade_table_1,
                        shadow_y[0], shadow_x[0] + hud_panel_width,
                        shadow_y[1], shadow_x[1] + hud_panel_width,
                        shadow_y[2], shadow_x[2] + hud_panel_width);
                    break;
                case 130:
                    draw_shadow_triangle(track_shade_table_2,
                        shadow_y[0], shadow_x[0] + hud_panel_width,
                        shadow_y[1], shadow_x[1] + hud_panel_width,
                        shadow_y[2], shadow_x[2] + hud_panel_width);
                    break;
                case 131:
                    draw_shadow_triangle(track_shade_table_3,
                        shadow_y[0], shadow_x[0] + hud_panel_width,
                        shadow_y[1], shadow_x[1] + hud_panel_width,
                        shadow_y[2], shadow_x[2] + hud_panel_width);
                    break;
                default:
                    draw_solid_triangle(
                        (unsigned char)track_objects[track_object_index].poly_color[track_vertex_index],
                        shadow_y[0], shadow_x[0] + hud_panel_width,
                        shadow_y[1], shadow_x[1] + hud_panel_width,
                        shadow_y[2], shadow_x[2] + hud_panel_width);
                    break;
                }
            }
            U4(); U4(); U4();
            if (track_decorations_enabled != 0) {
                track_decoration_index = track_polygon_links[track_object_index][objdraw_to_eax(track_vertex_index)];
                if (track_decoration_index != -1) {
                    track_decorations[track_decoration_index].screen_x =
                        track_decorations[track_decoration_index].x
                        - (objdraw_to_eax(camera_x) << 8) - objdraw_to_eax(viewport_half_width << 8);
                    track_decorations[track_decoration_index].screen_y =
                        track_decorations[track_decoration_index].y
                        - (camera_y << 8) - (viewport_half_height << 8);
                    track_decorations[track_decoration_index].screen_x =
                        ((((track_decorations[track_decoration_index].screen_x << 8)
                           / track_decorations[track_decoration_index].depth) + 128) >> 8)
                        + viewport_half_width;
                    track_decorations[track_decoration_index].screen_y =
                        ((((track_decorations[track_decoration_index].screen_y << 8)
                           / track_decorations[track_decoration_index].depth) + 128) >> 8)
                        + viewport_half_height;
                    if (track_decorations[track_decoration_index].screen_x > -track_decorations[track_decoration_index].width
                        && track_decorations[track_decoration_index].screen_y > -track_decorations[track_decoration_index].height
                        && track_decorations[track_decoration_index].screen_x < viewport_width
                        && track_decorations[track_decoration_index].screen_y < viewport_height) {
                        draw_track_decoration_sprite(
                            track_decorations[track_decoration_index].screen_x + hud_panel_width,
                            track_decorations[track_decoration_index].screen_y,
                            &track_decorations[track_decoration_index]);
                    }
                }
            }
        }
    }
    U4(); U4(); U4(); U4(); U4(); U4(); U4(); U4(); U4(); U4();
    U4(); U4(); U4();
}

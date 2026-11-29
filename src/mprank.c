#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "dpmi.h"
#include "profile.h"
#include "fixed.h"
#include "network.h"
#include "palette.h"
#include "race.h"
#include "soundcfg.h"
#include <fcntl.h>
#include <io.h>
#include "pcx.h"
#include <conio.h>
#include "racerun.h"
#include <i86.h>
#include <stdio.h>

int measure_text_rank(const char *text);

unsigned char gen_u1(void);
#pragma aux gen_u1 = "" value [cl] modify exact [cl];
void use_u1(unsigned char x);
#pragma aux use_u1 = "" parm nomemory [cl] modify exact [cl];
unsigned short gen_u2(void);
#pragma aux gen_u2 = "" value [cx] modify exact [cx];
void use_u2(unsigned short x);
#pragma aux use_u2 = "" parm nomemory [cx] modify exact [cx];
unsigned hh_edx(void);
#pragma aux hh_edx = "" value [edx] modify exact [];
void dd_edx(unsigned x);
#pragma aux dd_edx = "" parm nomemory [edx] modify exact [];
unsigned hh_ebx(void);
#pragma aux hh_ebx = "" value [ebx] modify exact [];
void dd_ebx(unsigned x);
#pragma aux dd_ebx = "" parm nomemory [ebx] modify exact [];
unsigned hh_edi(void);
#pragma aux hh_edi = "" value [edi] modify exact [];
void dd_edi(unsigned x);
#pragma aux dd_edi = "" parm nomemory [edi] modify exact [];

int hold_eax(void);
#pragma aux hold_eax = "" value [eax] modify exact [];
int hold_edx(void);
#pragma aux hold_edx = "" value [edx] modify exact [];
int hold_ebx(void);
#pragma aux hold_ebx = "" value [ebx] modify exact [];
int hold_ecx(void);
#pragma aux hold_ecx = "" value [ecx] modify exact [];
int hold_esi(void);
#pragma aux hold_esi = "" value [esi] modify exact [];
int hold_edi(void);
#pragma aux hold_edi = "" value [edi] modify exact [];
void drop6(int a, int d, int b, int c, int s, int di);
#pragma aux drop6 = "" parm nomemory [eax] [edx] [ebx] [ecx] [esi] [edi] modify exact [];
void bump_edx(int x);
#pragma aux bump_edx = "" parm nomemory [edx] modify exact [];
unsigned gen_u4(void);
#pragma aux gen_u4 = "" value [ecx] modify exact [ecx];
void use_u4(unsigned x);
#pragma aux use_u4 = "" parm nomemory [ecx] modify exact [ecx];

void draw_multiplayer_rank_rows(void)
{
    char text[20];
    unsigned hr_edx, hr_ebx, hr_edi;
    unsigned z0, z1, z2, z3, z4, z5, z6, z7, z8, z9, z10, z11;
    unsigned z12, z13, z14, z15, z16, z17, z18, z19, z20, z21, z22, z23;
    unsigned z24, z25, z26, z27, z28, z29, z30, z31, z32, z33, z34, z35;
    unsigned z36, z37, z38, z39, z40, z41, z42, z43, z44;
    unsigned short w0;
    unsigned z45, z46, z47, z48, z49, z50, z51, z52, z53, z54, z55, z56;
    unsigned z57, z58, z59, z60, z61, z62, z63, z64, z65, z66, z67, z68;
    unsigned z69, z70, z71, z72, z73, z74, z75, z76, z77, z78, z79, z80;
    unsigned z81, z82, z83, z84, z85, z86, z87, z88, z89, z90, z91, z92;
    unsigned z93, z94, z95, z96, z97;
    unsigned short w1;
    unsigned z98, z99, z100, z101, z102, z103, z104, z105, z106, z107, z108, z109;
    unsigned z110, z111, z112, z113, z114, z115, z116, z117, z118, z119, z120, z121;
    unsigned z122, z123, z124, z125, z126, z127, z128, z129, z130, z131, z132, z133;
    unsigned z134, z135, z136, z137, z138, z139, z140, z141, z142, z143, z144, z145;
    unsigned z146, z147, z148, z149, z150, z151, z152, z153, z154, z155, z156, z157;
    unsigned z158, z159, z160, z161, z162, z163;
    unsigned short w2;
    unsigned z164, z165, z166, z167;
    unsigned char b0;
    unsigned z168, z169, z170, z171, z172, z173, z174, z175, z176, z177, z178, z179;
    unsigned z180, z181, z182, z183, z184, z185, z186, z187;
    unsigned char b1;
    unsigned z188, z189, z190, z191, z192, z193;
    unsigned char b2;
    unsigned z194, z195, z196, z197, z198, z199, z200, z201, z202, z203, z204, z205;
    unsigned z206, z207, z208, z209, z210, z211, z212, z213, z214, z215, z216, z217;
    unsigned z218, z219, z220;
    unsigned char b3;
    unsigned z221, z222, z223, z224, z225, z226, z227, z228, z229, z230, z231, z232;
    unsigned z233, z234, z235, z236, z237, z238, z239, z240, z241, z242, z243, z244;
    unsigned z245, z246, z247, z248, z249, z250, z251, z252, z253, z254, z255, z256;
    unsigned z257, z258, z259;
    unsigned short w3;
    unsigned z260, z261, z262, z263, z264, z265, z266, z267, z268, z269, z270, z271;
    unsigned z272, z273, z274;
    unsigned char b4;
    unsigned z275, z276;
    unsigned char b5;
    unsigned z277, z278, z279, z280, z281, z282, z283, z284, z285, z286, z287, z288;
    unsigned z289, z290, z291, z292, z293, z294, z295, z296, z297;
    unsigned char b6;
    unsigned z298, z299, z300, z301, z302, z303, z304, z305, z306, z307, z308, z309;
    unsigned z310, z311, z312, z313, z314, z315, z316;
    unsigned char b7;
    unsigned z317, z318, z319, z320, z321, z322;
    int gap, first_row, row_step, row, h, r0, r1, r2, r3, r4, r5;
    r0 = hold_eax(); r1 = hold_edx(); r2 = hold_ebx();
    r3 = hold_ecx(); r4 = hold_esi(); r5 = hold_edi();
    h = signup_player_count * 64;
    drop6(r0, r1, r2, r3, r4, r5);
    gap = (350 - h) / (signup_player_count + 1);
    first_row = 108 + gap;
    row_step = 64 + gap;
    row = 0;
    if (signup_player_count <= 0) {
        bump_edx(first_row);
        return;
    }
    {
        unsigned char *destination;
        unsigned char *source;
        do {
            destination = menu_screen_buffer + (first_row + row_step * row) * 640 + 54;
            source = multiplayer_banner_bg;
            copy_menu_frame_words(destination, source, 184, 64);
            itoa(player_profiles[signup_player_count - row - 1].rank, text, 10);
            hr_edx = hh_edx(); hr_ebx = hh_ebx(); hr_edi = hh_edi();
            if (player_profiles[signup_player_count - row - 1].rank == 1) { dd_edx(hr_edx); dd_ebx(hr_ebx); dd_edi(hr_edi);
                draw_bitmap_text(big_font_white, help_font_widths, text,
                                 (first_row + 16 + row_step * row) * 640 + 70);
            } else { dd_edx(hr_edx); dd_ebx(hr_ebx); dd_edi(hr_edi);
                draw_bitmap_text(big_font_white, help_font_widths, text,
                                 (first_row + 16 + row_step * row) * 640 + 66);
            }
            strcpy(text, player_profiles[signup_player_count - row - 1].name);
            strupr(text);
            draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                             (first_row + 25 + row_step * row) * 640 + 96);
            itoa(player_profiles[signup_player_count - row - 1].points, text, 10);
            draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                             (first_row + 25 + row_step * row) * 640 + 226
                             - measure_text_rank(text));
            ++row;
        } while (row < signup_player_count);
    }
    z0 = gen_u4(); use_u4(z0); z1 = gen_u4(); use_u4(z1); z2 = gen_u4(); use_u4(z2);
    z3 = gen_u4(); use_u4(z3); z4 = gen_u4(); use_u4(z4); z5 = gen_u4(); use_u4(z5);
    z6 = gen_u4(); use_u4(z6); z7 = gen_u4(); use_u4(z7); z8 = gen_u4(); use_u4(z8);
    z9 = gen_u4(); use_u4(z9); z10 = gen_u4(); use_u4(z10); z11 = gen_u4(); use_u4(z11);
    z12 = gen_u4(); use_u4(z12); z13 = gen_u4(); use_u4(z13); z14 = gen_u4(); use_u4(z14);
    z15 = gen_u4(); use_u4(z15); z16 = gen_u4(); use_u4(z16); z17 = gen_u4(); use_u4(z17);
    z18 = gen_u4(); use_u4(z18); z19 = gen_u4(); use_u4(z19); z20 = gen_u4(); use_u4(z20);
    z21 = gen_u4(); use_u4(z21); z22 = gen_u4(); use_u4(z22); z23 = gen_u4(); use_u4(z23);
    z24 = gen_u4(); use_u4(z24); z25 = gen_u4(); use_u4(z25); z26 = gen_u4(); use_u4(z26);
    z27 = gen_u4(); use_u4(z27); z28 = gen_u4(); use_u4(z28); z29 = gen_u4(); use_u4(z29);
    z30 = gen_u4(); use_u4(z30); z31 = gen_u4(); use_u4(z31); z32 = gen_u4(); use_u4(z32);
    z33 = gen_u4(); use_u4(z33); z34 = gen_u4(); use_u4(z34); z35 = gen_u4(); use_u4(z35);
    z36 = gen_u4(); use_u4(z36); z37 = gen_u4(); use_u4(z37); z38 = gen_u4(); use_u4(z38);
    z39 = gen_u4(); use_u4(z39); z40 = gen_u4(); use_u4(z40); z41 = gen_u4(); use_u4(z41);
    z42 = gen_u4(); use_u4(z42); z43 = gen_u4(); use_u4(z43); z44 = gen_u4(); use_u4(z44);
    w0 = gen_u2(); use_u2(w0); z45 = gen_u4(); use_u4(z45); z46 = gen_u4(); use_u4(z46);
    z47 = gen_u4(); use_u4(z47); z48 = gen_u4(); use_u4(z48); z49 = gen_u4(); use_u4(z49);
    z50 = gen_u4(); use_u4(z50); z51 = gen_u4(); use_u4(z51); z52 = gen_u4(); use_u4(z52);
    z53 = gen_u4(); use_u4(z53); z54 = gen_u4(); use_u4(z54); z55 = gen_u4(); use_u4(z55);
    z56 = gen_u4(); use_u4(z56); z57 = gen_u4(); use_u4(z57); z58 = gen_u4(); use_u4(z58);
    z59 = gen_u4(); use_u4(z59); z60 = gen_u4(); use_u4(z60); z61 = gen_u4(); use_u4(z61);
    z62 = gen_u4(); use_u4(z62); z63 = gen_u4(); use_u4(z63); z64 = gen_u4(); use_u4(z64);
    z65 = gen_u4(); use_u4(z65); z66 = gen_u4(); use_u4(z66); z67 = gen_u4(); use_u4(z67);
    z68 = gen_u4(); use_u4(z68); z69 = gen_u4(); use_u4(z69); z70 = gen_u4(); use_u4(z70);
    z71 = gen_u4(); use_u4(z71); z72 = gen_u4(); use_u4(z72); z73 = gen_u4(); use_u4(z73);
    z74 = gen_u4(); use_u4(z74); z75 = gen_u4(); use_u4(z75); z76 = gen_u4(); use_u4(z76);
    z77 = gen_u4(); use_u4(z77); z78 = gen_u4(); use_u4(z78); z79 = gen_u4(); use_u4(z79);
    z80 = gen_u4(); use_u4(z80); z81 = gen_u4(); use_u4(z81); z82 = gen_u4(); use_u4(z82);
    z83 = gen_u4(); use_u4(z83); z84 = gen_u4(); use_u4(z84); z85 = gen_u4(); use_u4(z85);
    z86 = gen_u4(); use_u4(z86); z87 = gen_u4(); use_u4(z87); z88 = gen_u4(); use_u4(z88);
    z89 = gen_u4(); use_u4(z89); z90 = gen_u4(); use_u4(z90); z91 = gen_u4(); use_u4(z91);
    z92 = gen_u4(); use_u4(z92); z93 = gen_u4(); use_u4(z93); z94 = gen_u4(); use_u4(z94);
    z95 = gen_u4(); use_u4(z95); z96 = gen_u4(); use_u4(z96); z97 = gen_u4(); use_u4(z97);
    w1 = gen_u2(); use_u2(w1); z98 = gen_u4(); use_u4(z98); z99 = gen_u4(); use_u4(z99);
    z100 = gen_u4(); use_u4(z100); z101 = gen_u4(); use_u4(z101); z102 = gen_u4(); use_u4(z102);
    z103 = gen_u4(); use_u4(z103); z104 = gen_u4(); use_u4(z104); z105 = gen_u4(); use_u4(z105);
    z106 = gen_u4(); use_u4(z106); z107 = gen_u4(); use_u4(z107); z108 = gen_u4(); use_u4(z108);
    z109 = gen_u4(); use_u4(z109); z110 = gen_u4(); use_u4(z110); z111 = gen_u4(); use_u4(z111);
    z112 = gen_u4(); use_u4(z112); z113 = gen_u4(); use_u4(z113); z114 = gen_u4(); use_u4(z114);
    z115 = gen_u4(); use_u4(z115); z116 = gen_u4(); use_u4(z116); z117 = gen_u4(); use_u4(z117);
    z118 = gen_u4(); use_u4(z118); z119 = gen_u4(); use_u4(z119); z120 = gen_u4(); use_u4(z120);
    z121 = gen_u4(); use_u4(z121); z122 = gen_u4(); use_u4(z122); z123 = gen_u4(); use_u4(z123);
    z124 = gen_u4(); use_u4(z124); z125 = gen_u4(); use_u4(z125); z126 = gen_u4(); use_u4(z126);
    z127 = gen_u4(); use_u4(z127); z128 = gen_u4(); use_u4(z128); z129 = gen_u4(); use_u4(z129);
    z130 = gen_u4(); use_u4(z130); z131 = gen_u4(); use_u4(z131); z132 = gen_u4(); use_u4(z132);
    z133 = gen_u4(); use_u4(z133); z134 = gen_u4(); use_u4(z134); z135 = gen_u4(); use_u4(z135);
    z136 = gen_u4(); use_u4(z136); z137 = gen_u4(); use_u4(z137); z138 = gen_u4(); use_u4(z138);
    z139 = gen_u4(); use_u4(z139); z140 = gen_u4(); use_u4(z140); z141 = gen_u4(); use_u4(z141);
    z142 = gen_u4(); use_u4(z142); z143 = gen_u4(); use_u4(z143); z144 = gen_u4(); use_u4(z144);
    z145 = gen_u4(); use_u4(z145); z146 = gen_u4(); use_u4(z146); z147 = gen_u4(); use_u4(z147);
    z148 = gen_u4(); use_u4(z148); z149 = gen_u4(); use_u4(z149); z150 = gen_u4(); use_u4(z150);
    z151 = gen_u4(); use_u4(z151); z152 = gen_u4(); use_u4(z152); z153 = gen_u4(); use_u4(z153);
    z154 = gen_u4(); use_u4(z154); z155 = gen_u4(); use_u4(z155); z156 = gen_u4(); use_u4(z156);
    z157 = gen_u4(); use_u4(z157); z158 = gen_u4(); use_u4(z158); z159 = gen_u4(); use_u4(z159);
    z160 = gen_u4(); use_u4(z160); z161 = gen_u4(); use_u4(z161); z162 = gen_u4(); use_u4(z162);
    z163 = gen_u4(); use_u4(z163); w2 = gen_u2(); use_u2(w2); z164 = gen_u4(); use_u4(z164);
    z165 = gen_u4(); use_u4(z165); z166 = gen_u4(); use_u4(z166); z167 = gen_u4(); use_u4(z167);
    b0 = gen_u1(); use_u1(b0); z168 = gen_u4(); use_u4(z168); z169 = gen_u4(); use_u4(z169);
    z170 = gen_u4(); use_u4(z170); z171 = gen_u4(); use_u4(z171); z172 = gen_u4(); use_u4(z172);
    z173 = gen_u4(); use_u4(z173); z174 = gen_u4(); use_u4(z174); z175 = gen_u4(); use_u4(z175);
    z176 = gen_u4(); use_u4(z176); z177 = gen_u4(); use_u4(z177); z178 = gen_u4(); use_u4(z178);
    z179 = gen_u4(); use_u4(z179); z180 = gen_u4(); use_u4(z180); z181 = gen_u4(); use_u4(z181);
    z182 = gen_u4(); use_u4(z182); z183 = gen_u4(); use_u4(z183); z184 = gen_u4(); use_u4(z184);
    z185 = gen_u4(); use_u4(z185); z186 = gen_u4(); use_u4(z186); z187 = gen_u4(); use_u4(z187);
    b1 = gen_u1(); use_u1(b1); z188 = gen_u4(); use_u4(z188); z189 = gen_u4(); use_u4(z189);
    z190 = gen_u4(); use_u4(z190); z191 = gen_u4(); use_u4(z191); z192 = gen_u4(); use_u4(z192);
    z193 = gen_u4(); use_u4(z193); b2 = gen_u1(); use_u1(b2); z194 = gen_u4(); use_u4(z194);
    z195 = gen_u4(); use_u4(z195); z196 = gen_u4(); use_u4(z196); z197 = gen_u4(); use_u4(z197);
    z198 = gen_u4(); use_u4(z198); z199 = gen_u4(); use_u4(z199); z200 = gen_u4(); use_u4(z200);
    z201 = gen_u4(); use_u4(z201); z202 = gen_u4(); use_u4(z202); z203 = gen_u4(); use_u4(z203);
    z204 = gen_u4(); use_u4(z204); z205 = gen_u4(); use_u4(z205); z206 = gen_u4(); use_u4(z206);
    z207 = gen_u4(); use_u4(z207); z208 = gen_u4(); use_u4(z208); z209 = gen_u4(); use_u4(z209);
    z210 = gen_u4(); use_u4(z210); z211 = gen_u4(); use_u4(z211); z212 = gen_u4(); use_u4(z212);
    z213 = gen_u4(); use_u4(z213); z214 = gen_u4(); use_u4(z214); z215 = gen_u4(); use_u4(z215);
    z216 = gen_u4(); use_u4(z216); z217 = gen_u4(); use_u4(z217); z218 = gen_u4(); use_u4(z218);
    z219 = gen_u4(); use_u4(z219); z220 = gen_u4(); use_u4(z220); b3 = gen_u1(); use_u1(b3);
    z221 = gen_u4(); use_u4(z221); z222 = gen_u4(); use_u4(z222); z223 = gen_u4(); use_u4(z223);
    z224 = gen_u4(); use_u4(z224); z225 = gen_u4(); use_u4(z225); z226 = gen_u4(); use_u4(z226);
    z227 = gen_u4(); use_u4(z227); z228 = gen_u4(); use_u4(z228); z229 = gen_u4(); use_u4(z229);
    z230 = gen_u4(); use_u4(z230); z231 = gen_u4(); use_u4(z231); z232 = gen_u4(); use_u4(z232);
    z233 = gen_u4(); use_u4(z233); z234 = gen_u4(); use_u4(z234); z235 = gen_u4(); use_u4(z235);
    z236 = gen_u4(); use_u4(z236); z237 = gen_u4(); use_u4(z237); z238 = gen_u4(); use_u4(z238);
    z239 = gen_u4(); use_u4(z239); z240 = gen_u4(); use_u4(z240); z241 = gen_u4(); use_u4(z241);
    z242 = gen_u4(); use_u4(z242); z243 = gen_u4(); use_u4(z243); z244 = gen_u4(); use_u4(z244);
    z245 = gen_u4(); use_u4(z245); z246 = gen_u4(); use_u4(z246); z247 = gen_u4(); use_u4(z247);
    z248 = gen_u4(); use_u4(z248); z249 = gen_u4(); use_u4(z249); z250 = gen_u4(); use_u4(z250);
    z251 = gen_u4(); use_u4(z251); z252 = gen_u4(); use_u4(z252); z253 = gen_u4(); use_u4(z253);
    z254 = gen_u4(); use_u4(z254); z255 = gen_u4(); use_u4(z255); z256 = gen_u4(); use_u4(z256);
    z257 = gen_u4(); use_u4(z257); z258 = gen_u4(); use_u4(z258); z259 = gen_u4(); use_u4(z259);
    w3 = gen_u2(); use_u2(w3); z260 = gen_u4(); use_u4(z260); z261 = gen_u4(); use_u4(z261);
    z262 = gen_u4(); use_u4(z262); z263 = gen_u4(); use_u4(z263); z264 = gen_u4(); use_u4(z264);
    z265 = gen_u4(); use_u4(z265); z266 = gen_u4(); use_u4(z266); z267 = gen_u4(); use_u4(z267);
    z268 = gen_u4(); use_u4(z268); z269 = gen_u4(); use_u4(z269); z270 = gen_u4(); use_u4(z270);
    z271 = gen_u4(); use_u4(z271); z272 = gen_u4(); use_u4(z272); z273 = gen_u4(); use_u4(z273);
    z274 = gen_u4(); use_u4(z274); b4 = gen_u1(); use_u1(b4); z275 = gen_u4(); use_u4(z275);
    z276 = gen_u4(); use_u4(z276); b5 = gen_u1(); use_u1(b5); z277 = gen_u4(); use_u4(z277);
    z278 = gen_u4(); use_u4(z278); z279 = gen_u4(); use_u4(z279); z280 = gen_u4(); use_u4(z280);
    z281 = gen_u4(); use_u4(z281); z282 = gen_u4(); use_u4(z282); z283 = gen_u4(); use_u4(z283);
    z284 = gen_u4(); use_u4(z284); z285 = gen_u4(); use_u4(z285); z286 = gen_u4(); use_u4(z286);
    z287 = gen_u4(); use_u4(z287); z288 = gen_u4(); use_u4(z288); z289 = gen_u4(); use_u4(z289);
    z290 = gen_u4(); use_u4(z290); z291 = gen_u4(); use_u4(z291); z292 = gen_u4(); use_u4(z292);
    z293 = gen_u4(); use_u4(z293); z294 = gen_u4(); use_u4(z294); z295 = gen_u4(); use_u4(z295);
    z296 = gen_u4(); use_u4(z296); z297 = gen_u4(); use_u4(z297); b6 = gen_u1(); use_u1(b6);
    z298 = gen_u4(); use_u4(z298); z299 = gen_u4(); use_u4(z299); z300 = gen_u4(); use_u4(z300);
    z301 = gen_u4(); use_u4(z301); z302 = gen_u4(); use_u4(z302); z303 = gen_u4(); use_u4(z303);
    z304 = gen_u4(); use_u4(z304); z305 = gen_u4(); use_u4(z305); z306 = gen_u4(); use_u4(z306);
    z307 = gen_u4(); use_u4(z307); z308 = gen_u4(); use_u4(z308); z309 = gen_u4(); use_u4(z309);
    z310 = gen_u4(); use_u4(z310); z311 = gen_u4(); use_u4(z311); z312 = gen_u4(); use_u4(z312);
    z313 = gen_u4(); use_u4(z313); z314 = gen_u4(); use_u4(z314); z315 = gen_u4(); use_u4(z315);
    z316 = gen_u4(); use_u4(z316); b7 = gen_u1(); use_u1(b7); z317 = gen_u4(); use_u4(z317);
    z318 = gen_u4(); use_u4(z318); z319 = gen_u4(); use_u4(z319); z320 = gen_u4(); use_u4(z320);
    z321 = gen_u4(); use_u4(z321); z322 = gen_u4(); use_u4(z322);
}

void draw_race_signup_slots(void);
void blink_continue_prompt(void);
void load_ui_graphics(void);
void load_shop_graphics(void);
void load_race_menu_graphics(void);
void initialize_multiplayer_menu(void);
void leave_multiplayer_menu(int mode);

#define WRITE_COLOR \
    set_palette_bgr( \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][2], gain) + 32768) >> 16), \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][1], gain) + 32768) >> 16), \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][0], gain) + 32768) >> 16), \
        (unsigned char)i)

/* Zero-byte register tie-break guides for Watcom 10.6. */
int pin_eax(int x);
#pragma aux pin_eax = "" parm [eax] value [eax] modify nomemory exact [];
int pin_edx(int x);
#pragma aux pin_edx = "" parm [edx] value [edx] modify nomemory exact [];
int pin_ebx(int x);
#pragma aux pin_ebx = "" parm [ebx] value [ebx] modify nomemory exact [];
void *pin_edx_p(void *p);
#pragma aux pin_edx_p = "" parm [edx] value [edx] modify nomemory exact [];
void *pin_ebx_p(void *p);
#pragma aux pin_ebx_p = "" parm [ebx] value [ebx] modify nomemory exact [];

void show_multiplayer_results_screen(void)
{
    char num[40];
    char text[40];
    unsigned char places[4];
    int player_count;
    int i;
    int fade;
    int gain;
    int right, left;

    player_count = signup_player_count;
    memcpy(menu_screen_buffer, menu_background, 307200);
    copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 300, rank_column_graphic, 54, 386);
    copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 354, results_panel_graphic, 272, 386);
    copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 10, results_panel_graphic, 272, 386);
    strcpy(text, "Status after ");
    itoa(player_profiles[current_profile].races, num, 10);
    strcat(text, num);
    strcat(text, " race(s)");
    draw_bitmap_text(small_font_white, notice_font_widths, text, 452 * 640 + 46);
    draw_bitmap_text(small_font_white, notice_font_widths, "Multiplayer Ranking", 86 * 640 + 56);
    draw_race_signup_slots();

    i = 0;
L1:
    if (i < signup_player_count - 1) {
        if (player_profiles[i].total_income > player_profiles[i + 1].total_income) {
            int peer;
            left = i;
            right = i + 1;
            if (current_profile == left)
                current_profile = right;
            else if (right == current_profile)
                current_profile = left;
            memcpy(&profile_swap_buffer, &player_profiles[left], sizeof(profile_swap_buffer));
            memcpy(&player_profiles[left], &player_profiles[right], sizeof(profile_swap_buffer));
            memcpy(&player_profiles[right], &profile_swap_buffer, sizeof(profile_swap_buffer));
            for (peer = 0; peer < 4; ++peer) {
                if (race_network_order[peer] == left)
                    race_network_order[peer] = right;
                else if (race_network_order[peer] == right)
                    race_network_order[peer] = left;
            }
            {
                struct RaceState *rl = pin_edx_p(&race_states[left]);
                struct RaceState *rr;
                memcpy(&profile_swap_buffer, rl, sizeof(race_states[0]));
                rr = pin_ebx_p(&race_states[right]);
                memcpy(rl, rr, sizeof(race_states[0]));
                memcpy(rr, &profile_swap_buffer, sizeof(race_states[0]));
            }
            i = 0;
        } else {
            ++i;
        }
        goto L1;
    }

    i = 0;
L2:
    if (i < signup_player_count - 1) {
        if (pin_ebx(player_profiles[i].points) > player_profiles[i + 1].points) {
            int peer;
            left = i;
            right = i + 1;
            if (current_profile == left)
                current_profile = right;
            else if (right == current_profile)
                current_profile = left;
            memcpy(&profile_swap_buffer, &player_profiles[left], sizeof(profile_swap_buffer));
            memcpy(&player_profiles[left], &player_profiles[right], sizeof(profile_swap_buffer));
            memcpy(&player_profiles[right], &profile_swap_buffer, sizeof(profile_swap_buffer));
            for (peer = 0; peer < 4; ++peer) {
                if (race_network_order[peer] == left)
                    race_network_order[peer] = right;
                else if (race_network_order[peer] == right)
                    race_network_order[peer] = left;
            }
            {
                struct RaceState *rl = &race_states[pin_edx(left)];
                struct RaceState *rr;
                memcpy(&profile_swap_buffer, rl, sizeof(race_states[0]));
                rr = pin_edx_p(&race_states[right]);
                memcpy(rl, rr, sizeof(race_states[0]));
                memcpy(rr, &profile_swap_buffer, sizeof(race_states[0]));
            }
            i = 0;
        } else {
            ++i;
        }
        goto L2;
    }

    for (i = 0; i < signup_player_count; ++i)
        player_profiles[i].rank = signup_player_count - i;
    draw_multiplayer_rank_rows();

    strcpy(text, track_names[multiplayer_race_tracks[pin_eax(network_track_index)]]);
    itoa(signup_player_count, num, 10);
    strcat(text, " ");
    strcat(text, num);
    strcat(text, "-player race:");
    draw_bitmap_text(small_font_white, notice_font_widths, text, 86 * 640 + 490 - measure_text(text) / 2);

    for (i = 0; i < 4; ++i)
        places[i] = i;
    for (i = 0; i < player_count; ++i) {
        if (race_states[i].finish_position == 1)
            places[0] = i;
        if (race_states[i].finish_position == 2)
            places[1] = i;
        if (race_states[i].finish_position == 3)
            places[2] = i;
        if (race_states[i].finish_position == 4)
            places[3] = i;
    }
    draw_race_result_rows(signup_player_count, places);
    restore_menu_footer();
    draw_bitmap_text(small_font_white, notice_font_widths, "Press any key to continue...", 452 * 640 + 366);
    present_title_buffer();

    for (fade = 0; fade != (100 << 16); fade += 2 << 16) {
        wait_for_tick();
        gain = fade;
        for (i = 0; i < 256; ++i)
            WRITE_COLOR;
    }
    do {
        update_menu_frame();
        blink_continue_prompt();
    } while (!read_key());

    draw_race_statistics();
    draw_multiplayer_rank_rows();
    restore_menu_footer();
    draw_bitmap_text(small_font_white, notice_font_widths, "Please wait while loading...", 452 * 640 + 366);
    present_title_buffer();
    load_ui_graphics();
    load_shop_graphics();
    load_race_menu_graphics();
    restore_menu_footer();
    play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
    draw_bitmap_text(small_font_white, notice_font_widths, "Press any key to continue...", 452 * 640 + 366);
    present_title_buffer();
    do {
        update_menu_frame();
        blink_continue_prompt();
    } while (!read_key());

    for (i = 0; i < 4; ++i) {
        if (race_states[i].difficulty == -1 && !network_menu_ready) {
            initialize_multiplayer_menu();
            if (network_io_mode != 2)
                leave_multiplayer_menu(0);
            current_profile = 19;
            break;
        }
    }
    prepare_profile_menu_palette();
    if (!discounted_repairs && !multiplayer_results_pending && !network_menu_ready) {
        for (fade = 100 << 16; fade != -(2 << 16); fade -= 2 << 16) {
            wait_for_tick();
            gain = fade;
            for (i = 0; i < 96; ++i)
                WRITE_COLOR;
            i = 128;
            gain = fade;
            for (; i < 256; ++i)
                WRITE_COLOR;
        }
    }
    read_key();
    multiplayer_menu_idle = 1;
}


long get_file_length(const char *filename)
{
    int handle = open(filename, O_RDONLY | O_BINARY);
    long length = filelength(handle);

    close(handle);
    return length;
}

int encode_pcx_row(const unsigned char *data, int length)
{
    unsigned char previous = data[0];
    unsigned char count = 1;
    int total = 0;
    int index;
    int written;

    for (index = 1; index < length; ++index) {
        unsigned char next = *++data;

        if (next == previous) {
            ++count;
            if (count == 63) {
                written = write_pcx_run(previous, count);
                if (written == 0) {
                    return 0;
                }
                total += written;
                count = 0;
            }
        } else {
            if (count != 0) {
                written = write_pcx_run(previous, count);
                if (written == 0) {
                    return 0;
                }
                total += written;
            }
            count = 1;
            previous = next;
        }
    }
    if (count != 0) {
        written = write_pcx_run(previous, count);
        if (written == 0) {
            return 0;
        }
        total += written;
    }
    return total;
}

int write_pcx_run(unsigned char value, unsigned char count)
{
    if (count) {
        if (count == 1 && (value & 0xc0) != 0xc0) {
            if (putc(value, pcx_stream) == EOF) {
                return 0;
            }
            return 1;
        } else {
            if (putc(count | 0xc0, pcx_stream) == EOF) {
                return 0;
            }
            if (putc(value, pcx_stream) == EOF) {
                return 0;
            }
            return 2;
        }
    }
    return 0;
}

#pragma function(inp,outp)
void capture_menu_screenshot(void)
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
    fwrite(&pcx_header, 1, sizeof(pcx_header), pcx_stream);
    for (index = 0; index < 480; ++index)
        encode_pcx_row(menu_screen_buffer + index * 640, 640);
    (fputc)(12, pcx_stream);
    for (index = 0; index <= 255; ++index) {
        outp(VGA_DAC_READ_INDEX, index);
        red = (unsigned char)(inp(VGA_DAC_DATA) << 2);
        green = (unsigned char)(inp(VGA_DAC_DATA) << 2);
        blue = (unsigned char)(inp(VGA_DAC_DATA) << 2);
        fwrite(&red, 1, 1, pcx_stream);
        fwrite(&green, 1, 1, pcx_stream);
        fwrite(&blue, 1, 1, pcx_stream);
    }
    fclose(pcx_stream);
}

void begin_windows_critical_section(void)
{
    union REGS regs;
    struct SREGS segments;

    memset(&segments, 0, sizeof(segments));
    memset(&regs, 0, sizeof(regs));
    regs.w.ax = WIN_BEGIN_CRITICAL_SECTION;
    int386x(INT_DOS_MULTIPLEX, &regs, &regs, &segments);
}

void end_windows_critical_section(void)
{
    union REGS regs;
    struct SREGS segments;

    memset(&segments, 0, sizeof(segments));
    memset(&regs, 0, sizeof(regs));
    regs.w.ax = WIN_END_CRITICAL_SECTION;
    int386x(INT_DOS_MULTIPLEX, &regs, &regs, &segments);
}

#ifdef __WATCOMC__
void copy_masked_menu_tile(const unsigned char *mask, const unsigned char *background,
                          unsigned char *destination, unsigned width, unsigned height);
#pragma aux copy_masked_menu_tile = \
    "row:" \
    "mov ch,dl" \
    "column:" \
    "mov al,[esi]" \
    "or al,al" \
    "jz transparent" \
    "mov al,[edi]" \
    "mov [ebx],al" \
    "transparent:" \
    "inc ebx" \
    "inc esi" \
    "inc edi" \
    "dec ch" \
    "jnz column" \
    "add ebx,640" \
    "sub ebx,edx" \
    "add edi,640" \
    "sub edi,edx" \
    "dec cl" \
    "jnz row" \
    parm [esi] [edi] [ebx] [edx] [ecx] modify [eax ebx ecx esi edi];
#else
static void copy_masked_menu_tile(const unsigned char *mask, const unsigned char *background,
                                  unsigned char *destination, unsigned width, unsigned height)
{
    unsigned char rows = (unsigned char)height;
    do {
        unsigned char cols = (unsigned char)width;
        do {
            unsigned char m = *mask++;
            if (m != 0)
                *destination = *background;
            destination++;
            background++;
        } while (--cols != 0);
        destination = destination + 640 - width;
        background = background + 640 - width;
    } while (--rows != 0);
}
#endif

void wipe_menu_background(void)
{
    int frame;
    int sweep;
    int row;
    int y;
    int mask_offset;
    int x;

    for (sweep = 0; sweep < 43; ++sweep) {
        tick_menu_palette();
        row = 0;
        y = 75 * 640;
        do {
            int row_offset = y;

            frame = 0;
            mask_offset = 0;
            x = sweep * 15;
            for (; frame < 10; ++frame) {
                copy_masked_menu_tile(
                    color_bar_graphic + mask_offset,
                    menu_saved_screen + row_offset + x,
                    menu_screen_buffer + row_offset + x, 15, 15);
                x += 15;
                mask_offset += 225;
            }
            y += 15 * 640;
        } while (++row < 22);
        present_menu_rectangle(75 * 640 + sweep * 15,
                               menu_screen_buffer + 75 * 640 + sweep * 15, 150, 330);
    }
    read_key();
    read_extended_key();
}
#pragma aux tick_menu_palette modify [ebp];
void reveal_menu_background(int direction)
{
    int sweep;
    int row;
    int y;
    int frame;

    for (sweep = 0; sweep < 43; ++sweep) {
        int x;
        int mask_offset;

        tick_menu_palette();
        row = 0;
        y = 75 * 640;
        do {
            int row_offset;

            x = sweep * 15;
            frame = 0;
            mask_offset = 0;
            row_offset = y;
            for (; frame < 10; ++frame) {
                copy_masked_menu_tile(color_bar_graphic + mask_offset,
                                     menu_saved_screen + row_offset + x,
                                     menu_screen_buffer + row_offset + x, 15, 15);
                x += 15;
                mask_offset += 225;
            }
            y += 15 * 640;
        } while (++row < 22);
        present_menu_rectangle(75 * 640 + sweep * 15,
                               menu_screen_buffer + 75 * 640 + sweep * 15,
                               150, 22 * 15);
        if (direction == -1)
            set_master_gain(43 * (65536 / 43) - sweep * (65536 / 43));
        if (direction == 1)
            set_master_gain(sweep * (65536 / 43));
    }
    read_key();
    read_extended_key();
}
void reveal_tall_menu_background(int direction)
{
    int sweep;
    int frame;
    int row;
    int mask_offset;
    int x;
    int y;

    for (sweep = 0; sweep < 43; ++sweep) {
        tick_menu_palette();
        row = 0;
        y = 75 * 640;
        do {
            int row_offset, step;

            frame = 0;
            mask_offset = 0;
            for (step = 0; step < 1; ++step)
                row_offset = y + step;
            x = sweep * 15 + row_offset;
            for (; frame < 10; ++frame) {
                copy_masked_menu_tile(color_bar_graphic + mask_offset,
                                     menu_saved_screen + x - 1280,
                                     menu_screen_buffer + x - 1280, 15, 15);
                x += 15;
                mask_offset += 225;
            }
            y += 15 * 640;
        } while (++row < 27);
        present_menu_rectangle(73 * 640 + sweep * 15,
                               menu_screen_buffer + 75 * 640 + sweep * 15 - 1280,
                               150, 27 * 15);
        if (direction == -1)
            set_master_gain(43 * (65536 / 43) - sweep * (65536 / 43));
        if (direction == 1)
            set_master_gain(sweep * (65536 / 43));
    }
    read_key();
    read_extended_key();
}

void quit_on_ctrl_alt_del(void)
{
    save_configuration();
    release_menu_buffers();
    release_ui_buffers();
    release_game_buffers();
    release_race_buffers();
    close_sound_driver();
    shutdown_runtime();
    restore_keyboard();
    if (multiplayer_enabled) {
        shutdown_multiplayer();
    }
    restore_text_mode();
    printf("DEATH RALLY Exit: CTRL+ALT+DEL pressed.\n");
    exit(0x70);
}

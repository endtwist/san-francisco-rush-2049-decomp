/*
 * fe10_video — draw of the VIDEO menu screen (front-end state 0x1000).
 *
 * fe_video_draw (0x8010F218) is a blit info callback (the address sits in the screen's blit records); it returns 1 on both paths. It draws a test pattern into the 2D display list (32 grey bars 8 pixels wide, a black bar,
 * then white, black, red, green and blue rectangles), then either the screen-adjust view (fe_video_adjust) when 0x8011AC94 is 1, or the screen title (the "CONTROLLER %d" string in the pad-config states, otherwise string +0xD4),
 * and for each of four players with the flag 0x8011AD40[k] set the player's name and (players 0 and 1) a value line. fe_video_adjust (0x8010EA08) is the per-player screen-adjust view with the two box widgets.
 *
 * ROM: 0x8010F218 (2444 bytes)  fe_video_draw
 * ROM: 0x8010EA08 (2056 bytes)  fe_video_adjust
 */
#include "runtime/pp_rt.h"
#include <string.h>
#include "rom_calls.h"
#include "state.h"
#include "records.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define DLP      0x80149438u
#define MESGQ    0x801461D0u
#define GAME     0x8017A4E0u

/* one 8-byte display-list command: pointer += 8, then w1 / w0 */
static void dl(u32 w0, u32 w1)
{
    u32 p = LD(gfx2p);
    ST(gfx2p, p + 8);
    STR(track_render_x, p, word1, w1);
    STR(track_render_x, p, word0, w0);
}

/* FA prim colour, grey level g (byte) */
static void bar(u32 g)
{
    g &= 0xFF;
    dl(0xFA000000u, g << 24 | g << 16 | g << 8 | 0xFF);
}

/* F6 fill rectangle: x0 / x1 in bits 14.., y in the low bits */
static void rect(u32 x1, u32 y1, u32 x0, u32 y0)
{
    dl(((x1 & 0x3FF) << 14) | 0xF6000000u | y1, ((x0 & 0x3FF) << 14) | y0);
}

/* the font selection 0x800B4200 (its argument in s2, set in the ROM's delay
 * slot) inside the lock osRecvMesg / osSendMesg on 0x801461D0 */
static u32 mesg_setup(u32 font)
{
    rom_osRecvMesg(MESGQ, 0, 1);
    u32 v = text_font_set(font);
    rom_osSendMesg(MESGQ, 0, 0);
    return v;
}

/* the string s centred on x 0xA0 at y 10 */
static void centred(u32 s)
{
    u32 w = text_width(s, 0xFFFFFFFFu);
    text_draw((s32)(s16)(0xA0u - (w >> 1)), 10, s);
}

/* the two colour words 0x801146BC / 0x801146C0 -> 0x80118E28 / 0x80118E2C, the
 * first through the local word at fp + lo, the second kept at fp + lo + 4 */
static void colour_words(u32 fp, u32 lo)
{
    pp_st_u32(fp + lo, LD(g_text.menu_shadow_a));
    u32 a = pp_ld_u32(fp + lo);
    u32 b = LD(g_text.menu_shadow_b);
    ST(g_text.shadow_color_a, a);
    ST(g_text.shadow_color_b, b);
    pp_st_u32(fp + lo + 4, b);
}

/* players 0 / 1: the value line sprintf (buf, fmt, val > 0 ? pos : neg, val) at (x, y) */
static void player_value(u32 buf, u32 fmt, u32 pos, u32 neg, u32 val_addr, u32 x, u32 y)
{
    s32 v = pp_ld_s32(val_addr);
    u32 a2 = v > 0 ? pos : neg;
    CV(0x800B4360u, "iiii", "text_sprintf", 4, A(buf), A(fmt), A(a2), A((u32)v));
    text_draw((s32)(s16)x, (s32)(s16)y, buf);
}

/* one box widget of 0x8010EA08 (k 0: 0x8011AD54 / 0x8011AD60 / 0x8011AD80 /
 * 0x80156988 / +0x364; k 1: 0x8011AD58 / 0x8011AD64 / 0x8011AD84 / 0x801569B0 /
 * +0x368 and the two arrows) */
static void box(u32 fp, int k)
{
    u32 on = k ? 0x8011AD58u : 0x8011AD54u, hnd = k ? 0x8011AD64u : 0x8011AD60u;
    u32 hv = k ? 0x8011AD84u : 0x8011AD80u, hh = k ? 0x801569B0u : 0x80156988u;
    u32 off = k ? 0x368u : 0x364u;
    if (pp_ld_s8(on) != 1) {
        u32 a0 = pp_ld_u32(hnd);
        if (a0 != 0) {
            ui_box_release(a0);
            pp_st_u32(hnd, 0);
        }
        return;
    }
    mesg_setup(0xA);
    if (pp_ld_u32(hnd) == 0) {
        u32 v = text_wrap_line_count((s32)pp_ld_s16(hh), pp_ld_u32(LD(g_lang_strs) + off));
        s32 s0 = (s16)(k ? v + 1 : v);
        u32 n = text_line_height();
        s32 h = pp_ld_s16(hh);
        pp_st_u32(fp + 0x14, 0);
        pp_st_u32(fp + 0x18, 0);
        pp_st_u32(fp + 0x1C, 0);
        s32 t0 = (s16)(n * (u32)s0);
        s32 half = h / 2;
        pp_st_u32(fp + 0x10, 0xB0);
        pp_st_s16(hv, (s16)t0);
        pp_st_u32(hnd, ui_box_create(0x98 - half, 0x33, half + 0xA8, t0 + 0x3B, 0xB0, 0, 0, 0));
    }
    s32 t0 = pp_ld_s16(hv);
    u32 g = LD(g_lang_strs);
    pp_st_u32(fp + 0x10, 0xFFFFFFFFu);
    pp_st_u32(fp + 0x14, 0);
    u32 w = pp_ld_u32(g + off);
    pp_st_u32(fp + 0x18, w);
    text_draw_wrapped(0xA0, 0x37, (s32)pp_ld_s16(hh), t0, 0xFFFFFFFFu, 0, w);
    if (!k) return;
    u32 n = text_line_height();
    s32 h = pp_ld_s16(0x801569B0u);
    t0 = pp_ld_s16(0x8011AD84u);
    u32 tab = LD(menu_assets.strings);
    s32 y = t0 - (s32)n + 0x37;
    s32 x = 0xA0 - h / 4;
    u32 s3 = pp_ld_u32(tab + 4u * pp_ld_u16(LD(menu_assets.header) + 0x30));
    u32 a2 = LD(video_options.swap_rows) != 0 ? 0x16u : 1u;
    text_color_set(a2);
    s32 s2 = (s16)y;
    text_draw((s32)(s16)x, s2, s3);
    h = pp_ld_s16(0x801569B0u);
    u32 ix = pp_ld_u16(LD(menu_assets.header) + 0x30);
    x = h / 4 + 0xA0;
    s3 = pp_ld_u32(LD(menu_assets.strings) + 4u * ix + 4);
    a2 = LD(video_options.swap_rows) != 0 ? 1u : 0x16u;
    text_color_set(a2);
    text_draw((s32)(s16)x, s2, s3);
}

/* 0x8010EA08: the screen-adjust view (frame 0x138) */
void fe_video_adjust(void)
{
    pp_st_s16(0x801569B0u, 0xA0);
    PP_FRAME_ROM(fp, 0x138);
    pp_st_s16(0x80156988u, 0xA0);
    text_depth_set(0.0f);
    ST(justify_v, 1);
    ST(g_justify, 0);
    mesg_setup(0xD);
    text_color_set(1);
    pp_st_u32(fp + 0x10, fp + 0xF8);
    title_pos_calc(0, 0x8011AC84u, 0x80150B70u, 0, fp + 0xF8);
    u32 g = LD(g_lang_strs);
    s32 s1 = pp_ld_s16(fp + 0xF8), s0 = pp_ld_s16(fp + 0xFA);
    u32 s3 = pp_ld_u32(g + 0xD4);
    u32 w = text_width(s3, 0xFFFFFFFFu);
    text_draw((s32)(s16)((u32)s1 - (w >> 1)), (s32)(s16)s0, s3);
    mesg_setup(0xB);
    f32 f28 = pp_ld_f32(0x801249D4u), f26 = pp_ld_f32(0x801249D8u);
    f32 f24 = pp_ld_f32(0x801249DCu), f22 = pp_ld_f32(0x801249E0u);
    u32 buf = fp + 0xFC;
    for (u32 k = 0; k != 4; k++) {
        if (pp_ld_s8(0x8011AD40u + k) == 0) continue;
        u32 rec = 0x8011A994u + (k << 6);
        f32 x = pp_ld_f32(rec + 8);
        if (f22 < x && x < f24) continue;
        if (f26 < x && x < f28)
            screen_fade_set(128.0f);
        else
            screen_fade_set(-1.0f);
        if (pp_ld_f32(rec + 8) < pp_ld_f32(0x801249E4u)) {
            colour_words(fp, 0x90);
            text_color_set(1);
        } else {
            colour_words(fp, 0x88);
            text_color_set(0x16);
        }
        pp_st_u32(fp + 0x10, fp + 0xF8);
        title_pos_calc(0, rec + 0x30, 0x80150B70u, 0, fp + 0xF8);
        u32 nm = pp_ld_u32(LD(menu_assets.strings) + 4u * pp_ld_u16(LD(menu_assets.header) + 0x52) + 4 * k);
        s1 = pp_ld_s16(fp + 0xF8) - 0x37;
        s0 = pp_ld_s16(fp + 0xFA);
        text_draw((s32)(s16)s1, (s32)(s16)s0, nm);
        pp_st_u32(fp + 0x10, fp + 0xF8);
        title_pos_calc(0, rec + 0x130, 0x80150B70u, 0, fp + 0xF8);
        s1 = pp_ld_s16(fp + 0xF8) - 0x23;
        s0 = pp_ld_s16(fp + 0xFA);
        if (k == 0)
            player_value(buf, 0x8012265Cu, 0x80122664u, 0x80122668u, 0x8011AD4Cu, (u32)s1, (u32)s0);
        else if (k == 1)
            player_value(buf, 0x8012266Cu, 0x80122674u, 0x80122678u, 0x8011AD50u, (u32)s1, (u32)s0);
    }
    ST(g_justify, 1);
    ST(justify_v, 3);
    screen_fade_set(-1.0f);
    colour_words(fp, 0x78);
    text_depth_set(-1.0f);
    box(fp, 0);
    box(fp, 1);
    ST(g_justify, 0);
    ST(justify_v, 3);
}

/* 0x8010F218: the VIDEO screen's blit draw (a0 = the blit, saved only) */
s32 fe_video_draw(u32 a0)
{
    PP_FRAME_ROM(fp, 0x1C8);
    pp_st_u32(fp + 0x1C8, a0);
    dl(0xE7000000u, 0);
    dl(0xFCFFFFFFu, 0xFFFDF6FBu);
    dl(0xEE000000u, 0x00100000u);
    dl(0xFA000000u, 0xFFFFFFFFu);
    dl(0xF6080280u, 0x00060230u);
    /* the grey ramp: four bars per pass */
    u32 x = 0x20, s0 = 0, s1 = 8, s2 = 0x10, t4 = 0x18;
    do {
        bar(s0); rect(x + 8, 0x280, x, 0x230); x += 8;
        bar(s1); rect(x + 8, 0x280, x, 0x230); x += 8;
        bar(s2); rect(x + 8, 0x280, x, 0x230); x += 8;
        bar(t4); rect(x + 8, 0x280, x, 0x230); x += 8;
        t4 += 0x20; s2 += 0x20; s1 += 0x20; s0 += 0x20;
    } while (t4 != 0x118);
    dl(0xFA000000u, 0xFF);
    rect(x + 8, 0x280, x, 0x230);
    /* the colour patches */
    dl(0xFA000000u, 0xFFFFFFFFu);
    dl(0xF60E02D0u, 0x00060280u);
    dl(0xFA000000u, 0xFF);
    dl(0xF60E0320u, 0x000602D0u);
    dl(0xFA000000u, 0xFF0000FFu);
    u32 p = 0x68;
    rect(p, 0x320, 0x38, 0x280);
    u32 q = p + 0x20;
    dl(0xFA000000u, 0xFFFFFFFFu);
    rect(q, 0x2D0, p, 0x280);
    dl(0xFA000000u, 0xFF);
    rect(q, 0x320, p, 0x2D0);
    p = q + 0x30;
    dl(0xFA000000u, 0x00FF00FFu);
    rect(p, 0x320, q, 0x280);
    q = p + 0x20;
    dl(0xFA000000u, 0xFFFFFFFFu);
    rect(q, 0x2D0, p, 0x280);
    dl(0xFA000000u, 0xFF);
    rect(q, 0x320, p, 0x2D0);
    p = q + 0x30;
    dl(0xFA000000u, 0x0000FFFFu);
    rect(p, 0x320, q, 0x280);
    q = p + 0x20;
    dl(0xFA000000u, 0xFFFFFFFFu);
    rect(q, 0x2D0, p, 0x280);
    dl(0xFA000000u, 0xFF);
    rect(q, 0x320, p, 0x2D0);
    dl(0xE7000000u, 0);
    if (LD(video_options.rows_built) == 1) {
        fe_video_adjust();
        return 1;
    }
    text_depth_set(0.0f);
    mesg_setup(0xD);
    text_color_set(1);
    u32 buf = fp + 0x18C;
    if ((LD(g_gstate) & 0x7C0000u) && LD(video_options.controller_flag) != 0) {
        u32 a2 = LD(p1_cur, 5, buttons) + 1;
        CV(0x800B4360u, "iiii", "text_sprintf", 4, A(buf), A(0x80122628u), A(a2), A(pp_ld_u32(LD(g_lang_strs) + 0x3A4)));
        centred(buf);
    } else {
        centred(pp_ld_u32(LD(g_lang_strs) + 0xD4));
    }
    u32 s6 = (u32)text_line_height() * 2 + 10;
    mesg_setup(0xB);
    u32 s7 = LD(video_options.name_box.label_x) + 5;
    for (u32 k = 0; k != 4; k++) {
        if (pp_ld_s8(0x8011AD40u + k) == 0) continue;
        u32 a2 = k == pp_ld_u32(0x8011AD44u) ? 0x16u : 1u;
        text_color_set(a2);
        u32 nm = pp_ld_u32(LD(menu_assets.strings) + 4u * pp_ld_u16(LD(menu_assets.header) + 0x52) + 4 * k);
        s32 xr = (s16)(LD(video_options.name_box.label_x) - 5);
        u32 w = text_width(nm, 0xFFFFFFFFu);
        s32 y = (s16)s6;
        text_draw((s32)(s16)((u32)xr - w), y, nm);
        if (k == 0)
            player_value(buf, 0x8012263Cu, 0x80122644u, 0x80122648u, 0x8011AD4Cu, s7, (u32)y);
        else if (k == 1)
            player_value(buf, 0x8012264Cu, 0x80122654u, 0x80122658u, 0x8011AD50u, s7, (u32)y);
        s6 += (u32)text_line_height();
    }
    screen_fade_set(-1.0f);
    u32 a = LD(g_text.menu_shadow_a), b = LD(g_text.menu_shadow_b);
    ST(g_text.shadow_color_a, a);
    ST(g_text.shadow_color_b, b);
    pp_st_u32(fp + 0x88, a);
    pp_st_u32(fp + 0x8C, b);
    text_depth_set(-1.0f);
    return 1;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_video(const PPArg *a) { RET0; r.i = (u32)fe_video_draw(a[0].v.i); return r; }
static PPRet t_videoadj(const PPArg *a) { RET0; (void)a; fe_video_adjust(); return r; }
static const PPPortInfo vd_8010F218 = { "fe_video_draw", 0x8010F218u, "i", 'i', 32, t_video, 'h' };
static const PPPortInfo vd_8010EA08 = { "fe_video_adjust", 0x8010EA08u, "", 'v', 32, t_videoadj, 'h' };
const PPPortInfo *const fe10_video_entries[] = { &vd_8010F218, &vd_8010EA08, NULL };

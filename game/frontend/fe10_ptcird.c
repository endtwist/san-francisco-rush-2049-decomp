/* gamecore/frontend/fe10_ptcird.c — batch 14 post-race ports (docs/105): the body of the CIRCUIT select screen's
 * draw callback 0x803A5948 (declared in fe10_ptcir.c, whose other functions are lane b13a drafts validated
 * separately). Hand-ported 1:1 from the ROM disassembly (dumps/b13a/dis/803A5948.s; ovl1 image A). Every ROM store
 * and call kept in ROM order, every value read from the mirror (no ROM data compiled in). Registered (origin 'A')
 * through gamecore/ported/hand/playthru_adapters.c (fe10_ptcird_entries). Oracle: gamecore/frontend/test_fe10.sh
 * (target cird_draw, cases gen_cases_fe10_ptcird.py).
 *
 * 0x803A5948 fe_cir_draw (the blit's draw callback, a0 = the blit, spilled to its home slot only; frame 0x158; saves
 *   s0..s7, fp; returns 1). Nothing unless u32 0x803B33C0 (models built) == 1. render_helper (0), 0x800B669C (0, 1);
 *   the title: 0x800A6244 (0, 0x803B3270, 0x80150B70, 0, sp+0x84) projects the anchor to s16 (x, y) at sp+0x84;
 *   0x800B42F0 (0xD) font, colour 1, the string *(*0x8017A4E4 + 0xA8) at (0x800B71A0 (str, x), y) (0x800B71A0 =
 *   the left x that centres str on x). Then one of:
 *   - s8 0x803B3414 (name entry): 0x800B669C (0, 3), font 0xB, colour 1, *(T + 0xB0) centred on 0xA0 at y 0x3B
 *     (T = *0x8017A4E4); s8 0x803B341C or 0x803B3420: colour 5, *(T + 0x218) centred at y 0x4B. Colour 0xC, the 20
 *     typed characters u8 0x803BAD98 [i] (one-byte strings at sp+0x8C) centred on 0x77 + 9 (i % 10) at rows 9 apart
 *     from 0x5B (0x4B + 0x10). Colour 1, the 32 keys u8 *0x80116FE4 [k] centred on 0x63 + 0xB (k % 12), rows 0xB
 *     apart from 0x7E, colour 0x16 on the cursor s16 0x803B9A80; the END key *0x803B3454 (colour 0x16 on cursor
 *     -2) after the last key (+0xC). The box u32 0x803BACF0 (when non-zero): 0x800B39BC (box, 0x50, 0x37, 0xF0, 0xA5).
 *   - s8 0x803B3418 (YES / NO): 0x800B669C (1, 3), font 0xB, colour 1, 0x800BE078 (0xA0, 0x3B, 0x8C, 0x4E, -1, 0,
 *     *(T + 0x180)) (boxed text); y = 5 * line height + 0x3B; YES at x 0x91 and NO at 0xAF from the string table
 *     S = *0x8017A4F0 + 4 u16 *(*0x8017A4EC + 0x30) (+0 / +4), colour 0x16 on the choice s8 0x803BADC4 (0: NO).
 *     0x800B669C (0, 3); box: 0x800B39BC (box, 0x3C, 0x37, 0x104, 0x82).
 *   - else the list: font 0xB; for the 4 rows k (records 0x803B30C0 + 0x40 k): skipped when f32 0x803B9814 < hl <
 *     f32 0x803B9818 (hl = f32 +8) or when the alpha u8 +0x3C is 0; else 0x800ED66C ((f32) alpha), project +0x30,
 *     x = trunc ((f32) px - 35.0f * f32 0x803B33C8), 0x800BEA3C (s32 0x801146BC, s32 0x801146C0), colour 1 (hl <
 *     f32 0x803B981C) or 0x16, the row's text *(*0x8017A4F0 + 4 u16 *(*0x8017A4EC + 0x56) + 4 k) at (x, py). Row 1
 *     also the race count at the anchor 0x803B31F0: *(T + 0x2C0) when s8 (*0x803BAD90)[9] == s16 0x803B9A84, else
 *     sprintf (sp+0x8C, 0x803B875C, *(T + 0x148), s16 0x803B9A84 + 1); row 2 the circuit kind at 0x803B3230
 *     *(S' + 4 s32 0x803BAD38), S' = *0x8017A4F0 + 4 u16 *(*0x8017A4EC + 0x58). 0x800ED66C (-1.0f). Then the
 *     message box by s8 0x803B342C (circuit complete), u32 0x803BACF8 == 2 (points needed), s8 0x803B3428 (circuit
 *     kind info; u32 0x803BACF8 == 1: 0x803A5658 (), else the lines built by 0x8039BAE0 / 0x8039BA28 (s8 0x803B3424)
 *     or *(T + 0x130), then 0x8039B988 / 0x8039B908): each line sprintf'd / built into sp+0x8C, centred on 0xA0 from
 *     y 0x99 / 0x81, the box width w = max (0x14, widths) (compared unsigned, then s16), 0x800B39BC (box, 0x9C - w/2,
 *     0x95 / 0x7D, w/2 + 0xA4, y + 4); no message: 0x800B39BC (box, -0x14, 0x64, -0xA, 0x78).
 *   Every path ends with 0x800B669C (0, 3), render_helper (-1). The IPA helpers 0x8039B908 (s0 buffer, s1 player),
 *   0x8039B988 (s0, s2 player), 0x8039BA28 / 0x8039BAE0 (s0) take their inputs in s registers.
 *
 * fe10-mutate targets: cird_draw,cird_stand ; funcs: font,colour,text_at,centre_x,width,max_w,project,list_x,msg_line,fe_cir_draw,fe_cir_standings */
#include "ported/rt/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define TXT  0x8017A4E0u          /* +4 text table, +0xC language record, +0x10 string table */
#define BOX  0x803BACF0u
#define MSG  0x803BACF8u
#define CAM  0x80150B70u
#define PROG 0x803BAD90u

static void font(u32 f) { CI(0x800B42F0u, "i", "object_create", 1, A(f)); }
static void colour(u32 c) { CV(0x800B74A0u, "i", "dispatch_handler", 1, A(c)); }
static void text_at(s32 x, s32 y, u32 s) { CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)x), A((u32)(s32)(s16)y), A(s)); }
static s32 centre_x(u32 s, s32 x) { return (s32)CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s), A((u32)(s32)(s16)x)); }
static u32 width(u32 s) { return CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s), A(0xFFFFFFFFu)); }
static s32 line_h(void) { return (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0); }
static void mode(u32 a, u32 b) { CV(0x800B669Cu, "ii", "func_800B669C", 2, A(a), A(b)); }
static u32 txt(u32 off) { return pp_ld_u32(pp_ld_u32(TXT + 4) + off); }
/* the string table entry k of the language record's list at +off */
static u32 str_tab(u32 off, u32 k)
{
    return pp_ld_u32(pp_ld_u32(TXT + 0x10) + 4u * pp_ld_u16(pp_ld_u32(TXT + 0xC) + off) + 4u * k);
}

/* the message box width: the ROM keeps the larger of the running width w and the line's width, calling the width
 * function a second time when the line is not narrower (compared unsigned, kept as s16) */
static s32 max_w(s32 w, u32 s)
{
    if (width(s) < (u32)w) return (s16)w;
    return (s16)width(s);
}

/* 0x800A6244 (0, anchor, 0x80150B70, 0, out) -> s16 (x, y) at sp+0x84 */
static void project(u32 sp, u32 anchor) { CV(0x800A6244u, "iiiii", "func_800A6244", 5, A(0), A(anchor), A(CAM), A(0), A(sp + 0x84)); }

/* x = trunc.w ((f32) s16 px - 35.0f * f32 0x803B33C8) */
static s32 list_x(u32 sp)
{
    f32 f8 = 35.0f * pp_ld_f32(0x803B33C8u);
    f32 f6 = (f32)pp_ld_s16(sp + 0x84) - f8;
    return pp_f2i_s32((f64)f6);
}

/* one centred message line at y, then y += line height */
static s32 msg_line(u32 buf, s32 y)
{
    text_at(centre_x(buf, 0xA0), y, buf);
    return y + line_h();
}

static void box_at(u32 x0, u32 y0, u32 x1, u32 y1)
{
    CV(0x800B39BCu, "iiiii", "crowd_cheer_play", 5, A(pp_ld_u32(BOX)), A(x0), A(y0), A(x1), A(y1));
}

/* the message box sized by w (s16), rows y0 .. y + 4 */
static void msg_box(s32 w, u32 y0, s32 y)
{
    s32 h = w / 2;
    box_at((u32)(0x9C - h), y0, (u32)(h + 0xA4), (u32)(y + 4));
}

s32 fe_cir_draw(u32 a0)
{
    PP_FRAME_ROM(sp, 0x158);
    pp_st_u32(sp + 0x158, a0);
    if (pp_ld_u32(0x803B33C0u) != 1) return 1;
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    mode(0, 1);
    project(sp, 0x803B3270u);
    s32 x = pp_ld_s16(sp + 0x84), y = pp_ld_s16(sp + 0x86);
    font(0xD);
    colour(1);
    pp_st_u32(sp + 0x88, txt(0xA8));
    s32 cx = centre_x(pp_ld_u32(sp + 0x88), x);
    text_at(cx, y, pp_ld_u32(sp + 0x88));
    u32 buf = sp + 0x8C;
    if (pp_ld_s8(0x803B3414u) != 0) {
        /* name entry */
        mode(0, 3);
        font(0xB);
        s32 s1 = 0x73;
        colour(1);
        text_at(centre_x(txt(0xB0), 0xA0), 0x3B, txt(0xB0));
        s32 s5 = 0x4B;
        if (pp_ld_s8(0x803B341Cu) != 0 || pp_ld_s8(0x803B3420u) != 0) {
            colour(5);
            text_at(centre_x(txt(0x218), 0xA0), s5, txt(0x218));
        }
        s5 += 0x10;
        colour(0xC);
        pp_st_u8(sp + 0x8D, 0);
        u32 v1 = 0x803BAD98u;
        s32 i = 0;
        do {
            pp_st_u8(buf, pp_ld_u8(v1));
            s32 s2 = (s16)s5;
            pp_st_u32(sp + 0x58, v1);
            text_at(centre_x(buf, s1 + 4), s2, buf);
            i++;
            v1 = pp_ld_u32(sp + 0x58);
            if (i % 10 == 0) { s1 = 0x73; s5 += 9; }
            else s1 += 9;
            v1++;
        } while (i < 0x14);
        colour(1);
        s1 = 0x5E; s5 = 0x7E;
        s32 s2 = 0x7E;
        i = 0;
        do {
            pp_st_u8(buf, pp_ld_u8(pp_ld_u32(0x80116FE4u) + (u32)i));
            colour(i == pp_ld_s16(0x803B9A80u) ? 0x16 : 1);
            text_at(centre_x(buf, s1 + 5), s2, buf);
            i++;
            s1 += 0xB;
            if (i % 12 == 0) { s5 += 0xB; s2 = (s16)s5; s1 = 0x5E; }
        } while (i != 0x20);
        s32 cur = pp_ld_s16(0x803B9A80u);
        s1 += 0xC;
        colour(cur == -2 ? 0x16 : 1);
        text_at(centre_x(pp_ld_u32(0x803B3454u), s1 + 5), s2, pp_ld_u32(0x803B3454u));
        if (pp_ld_u32(BOX) != 0) box_at(0x50, 0x37, 0xF0, 0xA5);
    } else if (pp_ld_s8(0x803B3418u) != 0) {
        /* YES / NO */
        mode(1, 3);
        font(0xB);
        colour(1);
        CV(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, A(0xA0), A(0x3B), A(0x8C), A(0x4E), A(0xFFFFFFFFu), A(0), A(txt(0x180)));
        s32 h = line_h();
        s32 s5 = h * 5 + 0x3B;
        colour(pp_ld_s8(0x803BADC4u) != 0 ? 0x16 : 1);
        s32 s2 = (s16)s5;
        text_at(0x91, s2, str_tab(0x30, 0));
        colour(pp_ld_s8(0x803BADC4u) != 0 ? 1 : 0x16);
        text_at(0xAF, s2, str_tab(0x30, 1));
        mode(0, 3);
        if (pp_ld_u32(BOX) != 0) box_at(0x3C, 0x37, 0x104, 0x82);
    } else {
        /* the circuit list */
        font(0xB);
        u32 rec = 0x803B30C0u;
        for (s32 k = 0; k != 4; k++, rec += 0x40) {
            f32 hl = pp_ld_f32(rec + 8);
            if (pp_ld_f32(0x803B9814u) < hl && hl < pp_ld_f32(0x803B9818u)) continue;
            u32 alpha = pp_ld_u8(rec + 0x3C);
            if (alpha == 0) continue;
            pp_st_u32(sp + 0x50, 4u * (u32)k);
            CV(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af((f32)(s32)alpha));
            project(sp, rec + 0x30);
            s32 lx = list_x(sp);
            s32 ly = pp_ld_s16(sp + 0x86);
            if (pp_ld_f32(rec + 8) < pp_ld_f32(0x803B981Cu)) {
                CV(0x800BEA3Cu, "ii", "func_800BEA3C", 2, A(pp_ld_u32(0x801146BCu)), A(pp_ld_u32(0x801146C0u)));
                colour(1);
            } else {
                CV(0x800BEA3Cu, "ii", "func_800BEA3C", 2, A(pp_ld_u32(0x801146BCu)), A(pp_ld_u32(0x801146C0u)));
                colour(0x16);
            }
            text_at(lx, ly, pp_ld_u32(pp_ld_u32(TXT + 0x10) + 4u * pp_ld_u16(pp_ld_u32(TXT + 0xC) + 0x56) + pp_ld_u32(sp + 0x50)));
            if (k == 1) {
                project(sp, 0x803B31F0u);
                lx = list_x(sp);
                s32 race = pp_ld_s16(0x803B9A84u);
                ly = pp_ld_s16(sp + 0x86);
                u32 s;
                if (pp_ld_s8(pp_ld_u32(PROG) + 9) == race) s = txt(0x2C0);
                else {
                    CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(buf), A(0x803B875Cu), A(txt(0x148)), A((u32)(race + 1)));
                    s = buf;
                }
                text_at(lx, ly, s);
            }
            if (k == 2) {
                project(sp, 0x803B3230u);
                ly = pp_ld_s16(sp + 0x86);
                lx = list_x(sp);
                text_at(lx, ly, str_tab(0x58, pp_ld_u32(0x803BAD38u)));
            }
        }
        CV(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(-1.0f));
        if (pp_ld_s8(0x803B342Cu) != 0) {
            /* circuit complete */
            mode(0, 3);
            font(0xB);
            colour(1);
            CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(buf), A(0x803B8764u),
               A(str_tab(0x58, (u32)(s32)pp_ld_s8(pp_ld_u32(PROG) + 8))), A(txt(0x130)));
            s32 w = width(buf) < 0x14 ? 0x14 : (s16)width(buf);
            text_at(centre_x(buf, 0xA0), 0x99, buf);
            s32 s5 = line_h() + 0x99;
            s5 += line_h();
            CV(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(buf), A(txt(0x138)));
            CV(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(buf),
               A(pp_ld_u32(pp_ld_u32(TXT + 0x10) + 4u * pp_ld_u8(0x80154451u) + 4u * pp_ld_u16(pp_ld_u32(TXT + 0xC) + 0x6C))));
            CV(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(buf), A(0x803B87A4u));
            CV(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(buf), A(txt(0x204)));
            w = max_w(w, buf);
            s5 = msg_line(buf, s5);
            pp_st_s16(sp + 0x7A, (s16)w);
            CV(0x8039B908u, "ii", "func_8039B908", 2, A(buf), A(0));
            w = pp_ld_s16(sp + 0x7A);
            w = max_w(w, buf);
            s5 = msg_line(buf, s5);
            msg_box(w, 0x95, s5);
        } else if (pp_ld_u32(MSG) == 2) {
            /* points needed */
            mode(0, 3);
            font(0xB);
            colour(1);
            CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(buf), A(0x803B876Cu), A(str_tab(0x58, pp_ld_u32(0x803BAD38u))), A(txt(0xA8)));
            s32 w = width(buf) < 0x14 ? 0x14 : (s16)width(buf);
            text_at(centre_x(buf, 0xA0), 0x81, buf);
            s32 h = line_h();
            u32 kind = pp_ld_u32(0x803BAD38u);
            s32 t1 = pp_ld_s32(0x80111784u + 4u * kind);
            s32 s5 = h + 0x81;
            if (pp_ld_s8(0x80156994u) == 0 && !(t1 < 5)) t1 = 5;
            u32 t0 = kind == 3 ? 4 : 2;
            CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(buf), A(0x803B8774u), A(t0 * (u32)t1), A(txt(0x11C)));
            w = max_w(w, buf);
            s5 = msg_line(buf, s5);
            msg_box(w, 0x7D, s5);
        } else if (pp_ld_s8(0x803B3428u) == 0) {
            box_at((u32)-0x14, 0x64, (u32)-0xA, 0x78);
        } else {
            /* circuit kind info */
            mode(0, 3);
            font(0xB);
            colour(1);
            if (pp_ld_u32(MSG) == 1) {
                mode(0, 3);
                CV(0x803A5658u, "", "func_803A5658", 0);
                if (pp_ld_u32(BOX) != 0) box_at(0xC, 0x7D, 0x134, 0xCD);
            } else {
                s32 w, s5;
                if (pp_ld_s8(0x803B3424u) != 0) {
                    CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(buf), A(0x803B877Cu),
                       A(str_tab(0x58, (u32)(s32)pp_ld_s8(pp_ld_u32(PROG) + 8))), A(txt(0x10C)));
                    w = width(buf) < 0x14 ? 0x14 : (s16)width(buf);
                    text_at(centre_x(buf, 0xA0), 0x81, buf);
                    s5 = line_h() + 0x81;
                    pp_st_s16(sp + 0x70, (s16)w);
                    CV(0x8039BAE0u, "i", "func_8039BAE0", 1, A(buf));
                    w = pp_ld_s16(sp + 0x70);
                    w = max_w(w, buf);
                    s5 = msg_line(buf, s5);
                    pp_st_s16(sp + 0x70, (s16)w);
                    CV(0x8039BA28u, "i", "func_8039BA28", 1, A(buf));
                    w = pp_ld_s16(sp + 0x70);
                    w = max_w(w, buf);
                    s5 = msg_line(buf, s5);
                } else {
                    CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(buf), A(0x803B8784u),
                       A(str_tab(0x58, (u32)(s32)pp_ld_s8(pp_ld_u32(PROG) + 8))), A(txt(0x130)));
                    w = width(buf) < 0x14 ? 0x14 : (s16)width(buf);
                    text_at(centre_x(buf, 0xA0), 0x81, buf);
                    s5 = line_h() + 0x81;
                }
                s5 += line_h();
                CV(0x8039B988u, "ii", "func_8039B988", 2, A(buf), A(0));
                w = max_w(w, buf);
                s5 = msg_line(buf, s5);
                pp_st_s16(sp + 0x70, (s16)w);
                CV(0x8039B908u, "ii", "func_8039B908", 2, A(buf), A(0));
                w = pp_ld_s16(sp + 0x70);
                w = max_w(w, buf);
                s5 = msg_line(buf, s5);
                msg_box(w, 0x7D, s5);
            }
        }
    }
    mode(0, 3);
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    return 1;
}

/* ---- 0x803A5658 (frame 0xC0; batch 15 final lane F, docs/116): the circuit standings (fe_cir_draw while u32
 * 0x803BACF8 == 1). Font 10, colour 1, 0x800B3F00 (); then the six circuit records 0x80154450 + 0x4C k (loop limit 6 at
 * sp+0x4C): place p = +1 when the progress record's race (s8 +9 of *0x803BAD90) equals the race s16 0x803B9A84, else
 * the per-race place +4 + race (p >= 6: the "no result" text *(G[4] + 0x144) centred at y 0xA5 in font 10 / colour 1,
 * and the function ends). Column x0 = p < 3 ? 0x10 : 0xA0, row y = (p % 3) 24 + 0x81; colour 0x11 for a human
 * player (k < s16 0x8014A108) else 1, font 5, "p + 1" (0x803B878C) at (0x800B71A0 (it, x0 + 6), y + 1); font 11, the
 * name (the profile's +0x14 for a human, else *(0x801147C8 + 4 * u8 +0)) clipped to 0x78 at (x0 + 15, y + 2); the
 * points (u16 +2, or u8 +0x1C + race) "%d" (0x803B8790) + *(G[4] + 0x208) at (x0 + 15, y + 11). s0..s7 / fp are the
 * caller's registers, used unsaved (not observable). */
void fe_cir_standings(void)
{
    PP_FRAME_ROM(fp, 0xC0);
    font(0xA);
    colour(1);
    CI(0x800B3F00u, "", "text_glyph_height", 0);
    pp_st_u32(fp + 0x4C, 6);
    const u32 s6 = 0x80154450u, s7 = fp + 0x60, s4 = fp + 0x80;
    s32 s1 = 0;
    do {
        u32 rec = s6 + 0x4Cu * (u32)s1;
        s32 race = pp_ld_s16(0x803B9A84u);
        s32 p;
        if (pp_ld_s8(pp_ld_u32(PROG) + 9) == race) p = pp_ld_u8(rec + 1);
        else {
            p = pp_ld_u8(rec + (u32)race + 4);
            if (!(p < 6)) {
                font(0xA);
                colour(1);
                s32 x = centre_x(txt(0x144), 0xA0);
                text_at(x, 0xA5, txt(0x144));
                return;
            }
        }
        s32 x0 = p < 3 ? 0x10 : 0xA0;
        colour(s1 < pp_ld_s16(0x8014A108u) ? 0x11u : 1u);
        font(5);
        CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s4), A(0x803B878Cu), A((u32)(p + 1)));
        s32 x = centre_x(s4, x0 + 6);
        s32 y = (p % 3) * 24 + 0x81;
        text_at(x, y + 1, s4);
        font(0xB);
        if (s1 < pp_ld_s16(0x8014A108u))
            CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(s7), A(pp_ld_u32(pp_ld_u32(0x8014A160u + 0x4Cu * (u32)s1)) + 0x14));
        else
            CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(s7), A(pp_ld_u32(0x801147C8u + 4u * pp_ld_u8(rec))));
        s32 x1 = (s16)(x0 + 0xF);
        CV(0x800BE9A0u, "iiii", "text_clip", 4, A((u32)(s32)(s16)x1), A((u32)(s32)(s16)(y + 2)), A(0x78), A(s7));
        race = pp_ld_s16(0x803B9A84u);
        u32 pts = pp_ld_s8(pp_ld_u32(PROG) + 9) == race ? pp_ld_u16(rec + 2) : pp_ld_u8(rec + (u32)race + 0x1C);
        CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s4), A(0x803B8790u), A(pts));
        CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(s4), A(txt(0x208)));
        text_at(x1, y + 0xB, s4);
        s1++;
    } while (s1 < pp_ld_s32(fp + 0x4C));
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_draw(const PPArg *a) { RET0; r.i = (u32)fe_cir_draw(a[0].v.i); return r; }
static PPRet t_stand(const PPArg *a) { RET0; (void)a; fe_cir_standings(); return r; }
static const PPPortInfo c_5948 = { "fe_cir_draw", 0x803A5948u, "i", 'i', 32, t_draw, 'A' };
static const PPPortInfo c_5658 = { "fe_cir_standings", 0x803A5658u, "", 'v', 32, t_stand, 'A' };
const PPPortInfo *const fe10_ptcird_entries[] = { &c_5948, &c_5658, NULL };   /* + 0x803A5658 batch 15 final lane F, docs/116 */

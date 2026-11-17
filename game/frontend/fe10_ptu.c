/*
 * fe10_ptu — four post-race and pak functions: kills table, unlocks message, ghost save, ghost entry.
 *
 * results_kills_table_draw (0x80102980) draws the kills table; unlocks_msg_draw (0x80103D28) draws the new-unlocks message; ghost_save_draw (0x80104B14) draws the ghost save screen; pak_ghost_entry_add (0x800C7EC8)
 * adds a ghost entry to the pak. They use the text helpers of fe10_ptend and a framed text box (0x800BE078 with ui_box_move).
 *
 * ROM: 0x80102980 (1456 bytes)  results_kills_table_draw
 * ROM: 0x80103D28 (2516 bytes)  unlocks_msg_draw
 * ROM: 0x80104B14 (2404 bytes)  ghost_save_draw
 * ROM: 0x800C7EC8 (628 bytes)  pak_ghost_entry_add
 */
#include "runtime/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define MESGQ 0x801461D0u

static u32 lock(u32 font)
{
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(MESGQ), A(0), A(1));
    u32 v = CI(0x800B4200u, "i", "text_font_set", 1, A(font));
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(MESGQ), A(0), A(0));
    return v;
}
static void bgbox(u32 x, u32 w, u32 col, u32 y, u32 h)
{
    CV(0x80100D5Cu, "iiiii", "results_cell_box_draw", 5, A(x), A(w), A(col), A(y), A(h));
}
static u32 width(u32 s) { return CI(0x800B3FA4u, "ii", "text_width", 2, A(s), A(0xFFFFFFFFu)); }
static s32 line_h(void) { return (s32)CI(0x800B3F50u, "", "text_line_height", 0); }
static void colour(u32 c) { CV(0x800B74A0u, "i", "text_color_set", 1, A(c)); }
static void text(s32 x, s32 y, u32 s) { CV(0x800B71D4u, "iii", "text_draw", 3, A((u32)(s32)(s16)x), A((u32)(s32)(s16)y), A(s)); }
/* centred on x: x - (u32)width >> 1 */
static void ctext(s32 x, s32 y, u32 s)
{
    u32 w = width(s);
    text((s32)((u32)x - (w >> 1)), y, s);
}
static void box4(u32 c)
{
    pp_st_u8(c + 0, 0);
    pp_st_u8(c + 1, 0);
    pp_st_u8(c + 2, 0);
    pp_st_u8(c + 3, 0xC0);
}
/* team 0 -> byte 2, 1 -> byte 0, 2 -> bytes 1+0, 3 -> byte 1 (value v) */
static void tint(u32 c, s32 team, u32 v)
{
    if (team == 0) pp_st_u8(c + 2, (u8)v);
    else if (team == 1) pp_st_u8(c + 0, (u8)v);
    else if (team == 2) { pp_st_u8(c + 1, (u8)v); pp_st_u8(c + 0, (u8)v); }
    else if (team == 3) pp_st_u8(c + 1, (u8)v);
}

/* ---- 0x80102980 ------------------------------------------------------------------------------ */
void kills_table_draw(void)
{
    PP_FRAME_ROM(fp, 0x1E0);
    s32 n = pp_ld_s16(0x8014A108u);
    pp_st_u32(fp + 0x1A4, (u32)(n + 2));
    s32 C = n + 1;
    u32 col = fp + 0x18C;
    if ((s32)pp_ld_u32(fp + 0x1A4) > 0) {
        for (s32 r = 0; r != (s32)pp_ld_u32(fp + 0x1A4); r++) {
            if (C <= 0) continue;
            for (s32 c = 0; c != C; c++) {
                if (r == 0 && c == 0) continue;
                s32 R = (s32)pp_ld_u32(fp + 0x1A4);
                s32 y = (s32)((u32)r * 16u) - (s32)((u32)R * 16u) / 2 + 0x6E;
                s32 x = 0xA0 - (s32)((u32)C * 60u) / 2 + c * 60;
                s32 ys = y;
                if (r >= 2) {
                    if (r == 2 && c == 0) {
                        box4(col);
                        bgbox((u32)x, (u32)C * 60u, col, (u32)y, 8);
                    }
                    ys = y + 8;
                }
                box4(col);
                if (c != 0 && r != 0) {
                    s32 team = pp_ld_s8(0x8012E67Cu + (u32)c - 1);
                    tint(col, team, c + 1 == r ? 0x40 : 0x80);
                }
                bgbox((u32)x, 0x3C, col, (u32)ys, 0x10);
            }
        }
    }
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    lock(0xB);
    if ((s32)pp_ld_u32(fp + 0x1A4) > 0) {
        u32 s3 = 0;
        for (s32 r = 0; r != (s32)pp_ld_u32(fp + 0x1A4); r++) {
            if (C <= 0) continue;
            for (s32 c = 0; c != C; c++) {
                if (r == 0 && c == 0) continue;
                s32 R = (s32)pp_ld_u32(fp + 0x1A4);
                s32 y = (s32)((u32)r * 16u) - (s32)((u32)R * 16u) / 2 + 0x6E;
                if (r >= 2) y += 8;
                if (r == 0) {
                    s32 team = pp_ld_s8(0x8012E67Bu + (u32)c);
                    u32 rec = 0x8014A118u + 0x4Cu * (u32)c;
                    s32 x = 0xA0 - (s32)((u32)C * 60u) / 2;
                    colour(pp_ld_u32(0x801146ACu + 4u * (u32)team));
                    s3 = pp_ld_u32(pp_ld_u32(rec - 4)) + 0x14;
                    CV(0x800BE7BCu, "iii", "text_ellipsize_to_width", 3, A(fp + 0xD0), A(s3), A(0x3C));
                    text(x + c * 60 + 0x1E, y + 8, fp + 0xD0);
                    continue;
                }
                if (c == 0) {
                    if (r == 1) {
                        colour(1);
                        s3 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x208);
                    } else {
                        s32 team = pp_ld_s8(0x8012E67Au + (u32)r);
                        u32 rec = 0x8014A118u + 0x4Cu * (u32)r;
                        s32 x = 0xA0 - (s32)((u32)C * 60u) / 2;
                        colour(pp_ld_u32(0x801146ACu + 4u * (u32)team));
                        s3 = pp_ld_u32(pp_ld_u32(rec - 0x50)) + 0x14;
                        CV(0x800BE7BCu, "iii", "text_ellipsize_to_width", 3, A(fp + 0x40), A(s3), A(0x3C));
                        text(x + 0x1E, y + 8, fp + 0x40);
                        continue;
                    }
                } else if (r == 1) {
                    s3 = fp + 0x1A8;
                    u32 car = pp_ld_u8(0x8014A0CCu + 0x4Cu * (u32)c);
                    s32 sc = pp_ld_s8(0x80152BBBu + 0x3B8u * car);
                    colour(1);
                    CV(0x800B4360u, "iii", "text_sprintf", 3, A(s3), A(0x8012039Cu), A((u32)sc));
                } else {
                    s3 = fp + 0x1A8;
                    u32 k = 4u * (u32)c + (u32)r + 0x80149428u;
                    colour(c + 1 == r ? 4 : 1);
                    CV(0x800B4360u, "iii", "text_sprintf", 3, A(s3), A(0x801203A0u), A((u32)(s32)pp_ld_s8(k - 6)));
                }
                text((s32)((u32)c * 60u) - (s32)((u32)C * 60u) / 2 + 0xBE, y + 8, s3);
            }
        }
    }
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
}

/* ---- 0x80103D28 ------------------------------------------------------------------------------ */
/* count of newly earned items in one group: new s8 [nw + i] != 0 and old s8 [old + i] == 0 */
static s32 unlocks_count(u32 nw, u32 old, s32 cnt)
{
    s32 k = 0;
    for (s32 i = 0; i < cnt; i++)
        if (pp_ld_s8(nw + (u32)i) != 0 && pp_ld_s8(old + (u32)i) == 0) k++;
    return k;
}
/* the five formatted groups: per new item sprintf (buf, fmt, *(T + 4 u16 *(I + ti) + 4i), second) centred */
static s32 unlocks_draw(u32 nw, u32 old, s32 cnt, u32 fmt, u32 ti, u32 si, s32 x, s32 y, u32 buf)
{
    for (s32 i = 0; i < cnt; i++) {
        if (pp_ld_s8(nw + (u32)i) == 0 || pp_ld_s8(old + (u32)i) != 0) continue;
        u32 I = pp_ld_u32(0x8017A4ECu), T = pp_ld_u32(0x8017A4F0u), sec;
        u32 first = pp_ld_u32(T + 4u * pp_ld_u16(I + ti) + 4u * (u32)i);
        if (si == 0) sec = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0xA8);
        else sec = pp_ld_u32(T + 4u * pp_ld_u16(I + 4) + si);
        CV(0x800B4360u, "iiii", "text_sprintf", 4, A(buf), A(fmt), A(first), A(sec));
        ctext(x, y, buf);
        y += line_h();
    }
    return y;
}
void unlocks_msg_draw(void)
{
    PP_FRAME_ROM(fp, 0x108);
    lock(0xB);
    u32 flag = 0x80142694u;
    for (s32 p = 0; p < pp_ld_s16(0x8014A108u); p++, flag++) {
        if (pp_ld_s8(flag) == 0) continue;
        u32 up = (u32)p;
        u32 nA = 0x80150DD8u + 19u * up, nB = 0x80150E30u + 13u * up, nC = 0x80150E88u + 4u * up;
        u32 nD = 0x80150EB8u + 8u * up, nE = 0x80150ED8u + 9u * up, nF = 0x80150F00u + 5u * up, nG = 0x80150F40u + 6u * up;
        u32 oA = 0x801426A0u + 19u * up, oB = 0x801426F0u + 13u * up, oC = 0x80142750u + 4u * up;
        u32 oD = 0x80142780u + 8u * up, oE = 0x80142AD8u + 9u * up, oF = 0x80142D78u + 5u * up, oG = 0x80142DC0u + 6u * up;
        u32 t0 = 12u * up, t1 = 0x80149418u + 4u * up;
        pp_st_u32(fp + 0x38, nD);
        pp_st_u32(fp + 0x34, nE);
        pp_st_u32(fp + 0x30, nF);
        pp_st_u32(fp + 0x2C, nG);
        s32 k = 3;
        k += unlocks_count(nA, oA, 19);
        k += unlocks_count(nB, oB, 13);
        pp_st_u32(fp + 0x48, flag);
        k += unlocks_count(nC, oC, 4);
        pp_st_u32(fp + 0x3C, nC);
        k += unlocks_count(nD, oD, 8);
        pp_st_u32(fp + 0x4C, nA);
        pp_st_u32(fp + 0x40, nB);
        k += unlocks_count(nE, oE, 9);
        k += unlocks_count(nF, oF, 5);
        k += unlocks_count(nG, oG, 6);
        u32 lay = 48u * (u32)(s32)pp_ld_s16(0x80151AD0u) + t0;
        s32 x = pp_ld_s16(0x801148C0u + lay);
        pp_st_u32(fp + 0x28, t0);
        pp_st_u32(fp + 0x24, t1);
        s32 h = line_h();
        lay = 48u * (u32)(s32)pp_ld_s16(0x80151AD0u) + t0;
        s32 tot = (s32)((u32)h * (u32)k);
        s32 y = pp_ld_s16(0x801148C2u + lay) - tot / 2;
        if (pp_ld_u32(t1) != 0) {
            pp_st_u32(fp + 0x28, t0);
            pp_st_u32(fp + 0x24, t1);
            s32 h2 = line_h();
            u32 v1 = 48u * (u32)(s32)pp_ld_s16(0x80151AD0u) + t0 + 0x801148E8u;
            s32 x0 = pp_ld_s16(v1 - 0x30), w = pp_ld_s16(v1 - 0x2C);
            u32 hk = (u32)h2 * (u32)k;
            CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(t1)), A((u32)x0), A((u32)(y - 4)), A((u32)(w + x0)),
               A(hk + (u32)y + 4));
        }
        colour(1);
        s32 cx = (s16)x;
        u32 wt = width(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0xDC));
        text((s32)((u32)cx - (wt >> 1)), y, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0xDC));
        y += line_h();
        wt = width(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0xE0));
        text((s32)((u32)cx - (wt >> 1)), y, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0xE0));
        y += 2 * line_h();
        colour(0x16);
        for (s32 i = 0; i < 19; i++) {
            if (pp_ld_s8(nA + (u32)i) == 0 || pp_ld_s8(oA + (u32)i) != 0) continue;
            u32 s = 0x8011A8D8u + 4u * (u32)i;
            ctext(cx, y, pp_ld_u32(s));
            y += line_h();
        }
        for (s32 i = 0; i < 13; i++) {
            if (pp_ld_s8(nB + (u32)i) == 0 || pp_ld_s8(oB + (u32)i) != 0) continue;
            u32 s = 0x80110D70u + 4u * (u32)i;
            ctext(cx, y, pp_ld_u32(s));
            y += line_h();
        }
        u32 buf = fp + 0xB8;
        y = unlocks_draw(nC, oC, 4, 0x8012062Cu, 0x58, 0, cx, y, buf);
        y = unlocks_draw(nD, oD, 8, 0x80120634u, 8, 4, cx, y, buf);
        y = unlocks_draw(nE, oE, 9, 0x8012063Cu, 0xC, 0xC, cx, y, buf);
        y = unlocks_draw(nF, oF, 5, 0x80120644u, 0xE, 0x10, cx, y, buf);
        y = unlocks_draw(nG, oG, 6, 0x8012064Cu, 0x10, 0x14, cx, y, buf);
    }
}

/* ---- 0x80104B14 ------------------------------------------------------------------------------ */
/* sprintf (buf, fmt, t/60, t%60, (t*1000)%1000) of a record time, truncated as the ROM (trunc.w.s) */
static void gs_time(u32 buf, u32 fmt, f32 t)
{
    s32 s = pp_f2i_s32(t);
    f32 ms = t * 1000.0f;
    f32 mn = t / 60.0f;
    s32 m = pp_f2i_s32(mn);
    s32 q = pp_f2i_s32(ms);
    CV(0x800B4360u, "iiiii", "text_sprintf", 5, A(buf), A(fmt), A((u32)m), A((u32)(s % 60)), A((u32)(q % 1000)));
}
/* the framed message box between 0x80118E20 = 1 / 0x80118E24 = 3 and 0x80118E20 = 0 / 0x80118E24 = 3 */
static void gs_box(s32 lines, u32 str)
{
    s32 h;
    if (lines == 4) {             /* 0x801460FC: the line height is read before the two stores */
        h = line_h();
        pp_st_u32(0x80118E20u, 1);
        pp_st_u32(0x80118E24u, 3);
    } else {
        pp_st_u32(0x80118E20u, 1);
        pp_st_u32(0x80118E24u, 3);
        h = line_h();
    }
    s32 hh = (s16)(u32)(h * lines);
    CV(0x800BE078u, "iiiiiii", "text_draw_wrapped", 7, A(0xA0), A(0x6E), A(0x82), A((u32)hh), A(0xFFFFFFFFu), A(0), A(str));
    pp_st_u32(0x80118E20u, 0);
    pp_st_u32(0x80118E24u, 3);
}
void ghost_save_draw(void)
{
    PP_FRAME_ROM(fp, 0x240);
    lock(0xD);
    colour(1);
    u32 s5 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x36C);
    ctext(0xA0, 0xA, s5);
    lock(0xB);
    s5 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x370);
    ctext(0xA0, 0x37, s5);
    lock(0xA);
    s32 y = line_h() + 0x37;
    s5 = pp_ld_u32(pp_ld_u32(0x801461A8u)) + 0xA;
    ctext(0xA0, y, s5);
    y += line_h();
    lock(2);
    u32 s3 = fp + 0x1A0;
    gs_time(s3, 0x80120654u, pp_ld_f32(pp_ld_u32(pp_ld_u32(0x801461A8u)) + 0x20));
    ctext(0xA0, y, s3);
    if (pp_ld_s8(0x801460F0u) == 1) {
        lock(0xA);
        s32 port = pp_ld_s8(0x801460C0u);
        u32 rec = pp_ld_u32(0x80146198u + 4u * (u32)port);
        CV(0x800B4360u, "iii", "text_sprintf", 3, A(fp + 0x1B0), A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x37C)), A(pp_ld_u32(rec) + 0xA));
        gs_box(6, fp + 0x1B0);
        return;
    }
    if (pp_ld_s8(0x801460FCu) == 1) {
        lock(0xA);
        gs_box(4, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x374));
        y = 2 * line_h() + 0x6E;
        s32 yes = pp_ld_s8(0x80146131u);
        colour(yes != 0 ? 0x16 : 1);
        u32 I = pp_ld_u32(0x8017A4ECu), T = pp_ld_u32(0x8017A4F0u);
        s5 = pp_ld_u32(T + 4u * pp_ld_u16(I + 0x30));
        s32 sy = (s16)y;
        ctext(0x91, sy, s5);
        colour(pp_ld_s8(0x80146131u) != 0 ? 1 : 0x16);
        I = pp_ld_u32(0x8017A4ECu); T = pp_ld_u32(0x8017A4F0u);
        s5 = pp_ld_u32(T + 4u * pp_ld_u16(I + 0x30) + 4);
        ctext(0xAF, sy, s5);
        return;
    }
    if (pp_ld_s8(0x80146148u) == 1) {
        lock(0xA);
        s32 port = pp_ld_s8(0x801460C0u);
        CV(0x800B4360u, "iii", "text_sprintf", 3, A(fp + 0x1B0), A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x378)),
           A(pp_ld_u32(0x8011EAD0u + 4u * (u32)port)));
        gs_box(6, fp + 0x1B0);
        return;
    }
    lock(0xA);
    y = 0x6E;
    for (s32 i = 0; i != 4; i++) {
        colour(i == (s32)pp_ld_u32(0x80144DA0u) ? 0x16 : 1);
        pp_st_u8(s3, 0);
        if (i == 1) {
            s32 port = pp_ld_s8(0x801460C0u);
            s32 v = (s32)pp_ld_u32(0x801461C0u + 4u * (u32)port);
            u32 E = pp_ld_u32(0x8017A4E4u);
            switch (v) {
            case -5: s5 = pp_ld_u32(E + 0x280); break;
            case -4: s5 = pp_ld_u32(E + 0x294); break;
            case -3: s5 = pp_ld_u32(E + 0x2A4); break;
            case -2: s5 = pp_ld_u32(E + 0x298); break;
            case -1: s5 = pp_ld_u32(E + 0x2A0); break;
            case 0: {
                u32 I = pp_ld_u32(0x8017A4ECu), T = pp_ld_u32(0x8017A4F0u);
                s5 = pp_ld_u32(T + 4u * pp_ld_u16(I + 0x5C) + 4u * (u32)i);
                break;
            }
            case 1: case 2: {
                u32 r = pp_ld_u32(pp_ld_u32(0x80146198u + 4u * (u32)port));
                s5 = r + 0xA;
                gs_time(s3, 0x80120664u, pp_ld_f32(r + 0x20));
                v = (s32)pp_ld_u32(0x801461C0u + 4u * (u32)(s32)pp_ld_s8(0x801460C0u));
                break;
            }
            default: break;
            }
            if (v == 2) colour(5);
        } else {
            u32 I = pp_ld_u32(0x8017A4ECu), T = pp_ld_u32(0x8017A4F0u);
            s5 = pp_ld_u32(T + 4u * pp_ld_u16(I + 0x5C) + 4u * (u32)i);
        }
        if (i == 2) {
            s32 v = (s32)pp_ld_u32(0x801461C0u + 4u * (u32)(s32)pp_ld_s8(0x801460C0u));
            if (v != 0 && v != 1) colour(4);
        }
        if (i == 1) {
            ctext(0xA0, y, s5);
            y += line_h();
            if (pp_ld_u8(s3) != 0) {
                lock(2);
                ctext(0xA0, y, s3);
                lock(0xA);
            }
        } else {
            s32 sy = (s16)y;
            text(0x5F, sy, s5);
            if (i == 0) {
                u32 nm = pp_ld_u32(0x8011EAD0u + 4u * (u32)(s32)pp_ld_s8(0x801460C0u));
                u32 w = width(nm);
                text((s32)(0xE1u - w), sy, pp_ld_u32(0x8011EAD0u + 4u * (u32)(s32)pp_ld_s8(0x801460C0u)));
            }
        }
        colour(1);
        y += line_h();
    }
}

/* ---- 0x800C7EC8 ------------------------------------------------------------------------------ */
u32 pak_ghost_entry_add(u32 entry)
{
    PP_FRAME_ROM(fp, 0x20);
    const u32 L = 0x8012E6D8u;
    for (u32 n = pp_ld_u32(L + 8); n != 0;) {
        u32 r = pp_ld_u32(n);
        if (entry == pp_ld_u32(r + 8)) return 0;
        n = pp_ld_u32(r);
    }
    CV(0x800A2990u, "iii", "pak_note_load", 3, A(entry), A(0), A(pp_ld_u32(pp_ld_u32(entry) + 0x40)));
    u32 e = pp_ld_u32(entry);
    if (pp_ld_u32(e + 0x48) == 0) return 0;
    u32 c = pp_ld_u8(e + 0x10), f = pp_ld_u8(e + 0x11);
    u32 S = 64u * c + 4u * f + 0x8013C128u;
    u32 R = 0x300u * c + 0x30u * f + 0x8013E5D8u;
    pp_st_u32(S, R);
    pp_st_u32(R + 8, entry);
    pp_st_u32(pp_ld_u32(entry) + 8, 0x80094C28u);
    pp_st_u32(pp_ld_u32(pp_ld_u32(R + 8)) + 0xC, 0x800949D4u);
    pp_st_u32(R + 0x2C, pp_ld_u32(pp_ld_u32(pp_ld_u32(R + 8)) + 0x48));
    pp_st_u32(fp + 0x1C, S);
    pp_st_u32(fp + 0x18, R);
    pp_st_u32(fp + 4, 0);
    /* 0x800C7818: handle in fp, repair flag in this frame's outgoing word sp+4 (IPA map `800C7818 fp,sp+4`); passed as
     * the callee's second argument so a C port gets it too */
    u32 v = CI(0x800C7818u, "ii", "pak_note_check_repair", 2, A(S), A(pp_ld_u32(fp + 4)));
    R = pp_ld_u32(fp + 0x18);
    S = pp_ld_u32(fp + 0x1C);
    if (v != 0) {
        pp_st_u32(fp + 4, 1);
        pp_st_u32(fp + 0x18, R);
        pp_st_u32(fp + 0x1C, S);
        v = CI(0x800C7818u, "ii", "pak_note_check_repair", 2, A(S), A(pp_ld_u32(fp + 4)));
        R = pp_ld_u32(fp + 0x18);
        S = pp_ld_u32(fp + 0x1C);
        if (v == 0) return 0;
    }
    u32 name = R + 0x14;
    CV(0x80007C68u, "iii", "memcpy", 3, A(name), A(pp_ld_u32(pp_ld_u32(R + 0x2C)) + 0xD), A(0xD));
    CV(0x80007C68u, "iii", "memcpy", 3, A(R + 0xC), A(pp_ld_u32(pp_ld_u32(R + 0x2C)) + 4), A(8));
    CV(0x80007C68u, "iii", "memcpy", 3, A(R + 0x21), A(pp_ld_u32(pp_ld_u32(R + 0x2C)) + 0x3C), A(0xB));
    u32 node;
    if (pp_ld_s8(0x80117428u) == 0 && pp_ld_u32(L + 8) == 0) {
        for (u32 i = 0; i != 0x15; i++)
            pp_st_u8(0x80146108u + i, (u8)CI(0x800B4B94u, "ii", "profile_option_get", 2, A(S), A(i & 0xFF)));
        pp_st_u8(0x80146119u, 1);
        u32 o = CI(0x800B4B94u, "ii", "profile_option_get", 2, A(S), A(0x10));
        pp_st_u8(0x80146118u, (u8)o);
        pp_st_u16(0x8013FEC8u, (u16)o);
        CV(0x800A510Cu, "", "lang_update", 0);
        CV(0x80001F2Cu, "ii", "update_viewport", 2, A((u32)(s32)pp_ld_s8(0x8014611Bu)), A((u32)(s32)pp_ld_s8(0x8014611Cu)));
    }
    node = pp_ld_u32(L + 8);
    while (node != 0) {
        if ((s32)CI(0x8008AD04u, "ii", "strcmp", 2, A(pp_ld_u32(node) + 0x14), A(name)) > 0) break;
        node = pp_ld_u32(pp_ld_u32(node));
    }
    CV(0x80091FBCu, "iii", "list_insert_before", 3, A(L), A(S), A(node));
    CV(0x800C734Cu, "i", "records_merge_player", 1, A(S));
    CV(0x800C7308u, "i", "pak_note_image_release", 1, A(S));
    return S;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_kills(const PPArg *a) { RET0; (void)a; kills_table_draw(); return r; }
static PPRet t_unlocks(const PPArg *a) { RET0; (void)a; unlocks_msg_draw(); return r; }
static PPRet t_ghost(const PPArg *a) { RET0; (void)a; ghost_save_draw(); return r; }
static PPRet t_pakadd(const PPArg *a) { RET0; r.i = pak_ghost_entry_add(a[0].v.i); return r; }
static const PPPortInfo e_80102980 = { "results_kills_table_draw", 0x80102980u, "", 'v', 32, t_kills, 'h' };
static const PPPortInfo e_80103D28 = { "unlocks_msg_draw", 0x80103D28u, "", 'v', 32, t_unlocks, 'h' };
static const PPPortInfo e_80104B14 = { "ghost_save_draw", 0x80104B14u, "", 'v', 32, t_ghost, 'h' };
static const PPPortInfo e_800C7EC8 = { "pak_ghost_entry_add", 0x800C7EC8u, "i", 'i', 32, t_pakadd, 'h' };
const PPPortInfo *const fe10_ptu_entries[] = { &e_80102980, &e_80103D28, &e_80104B14, &e_800C7EC8, NULL };

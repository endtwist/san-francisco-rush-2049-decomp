/* gamecore/frontend/fe10_cardraw.c — front-end overlay (image A): the car-select
 * UI draw callbacks, hand-ported 1:1 from the ROM disassembly
 * (tools/playable/mdis.py ADDR fn --dump dumps/load10/emu/c02_car.bin.gz),
 * lane fedraw (docs/076 sec. 11). Every ROM store and call is kept, in ROM
 * order; every value is read from the mirror (no ROM data compiled in).
 * Registered for image A (origin 'A') by gamecore/ported/hand/fe10_adapters.c.
 *
 * The UI element walker calls a callback with a0 = the 0x40-byte element whose
 * +0x28 word holds the callback (car select: elements from 0x80146790 on);
 * every callback returns 1. Element fields used here: +0x04 colour pointer,
 * +0x0E/+0x10 s16 x / y, +0x14/+0x16 s16 width / height, +0x18 u8 alpha,
 * +0x1C/+0x1E/+0x20/+0x22 s16 clip rows / columns, +0x28 callback (0 = off),
 * +0x2C packed word (bits 0..3 / 4..7 / 8..11, 16..: indices, bit 31 laid out,
 * bits 28..31 colour index on the stat bars).
 * Shared data: s16 0x8014A108 players, s32 0x8014A110 game mode, s8
 * 0x803BA028 [p] player confirmed, 0x803AF9A8 + p * 0xB00 the per-player
 * screen records (0x40 bytes per row: +8 f32 slide, +0x3C u8 alpha, +0x30 /
 * +0x4F0 positions), s8 0x803B9FD0 [p] the car index, 0x80150B70 + p * 0x98
 * the per-player viewports. 0x80094F88 (e, hide) answers 1 when the element
 * is hidden (then the callback returns at once); 0x80094EC8 (e) commits it;
 * 0x800A6244 (p, pos, viewport, 0, out) projects to screen x / y (s16 pair).
 *
 *  0x803A3A6C  stat-bar colour: k = (+0x2C >> 16) & 0xFF row, p = +0x2C & 15.
 *              Player gone -> hide, callback off; confirmed -> hide. Else
 *              hide = !(lo < slide < hi) || alpha == 0 (rodata 0x803B97A0 /
 *              A4); placed at the row's projected +0x4F0 centred; alpha from
 *              the row; rows 7 / 8 / 9: colour index c = the car's s8 entry
 *              of 0x80111611 / 0x80111655 / 0x80111699 (+ p * 13 + car), slot
 *              j = 0 / 1 / 2 (other rows: both read from the frame words
 *              sp+0x30 / sp+0x38 as the ROM does); RGB from 0x801226C0 [c]
 *              into 0x803B9B60 + p * 12 + j * 4 (+3 = alpha), +4 = it,
 *              +0x2C bits 28..31 = c.
 *  0x803A3DA4  stat bars (k = +0x2C >> 16, r = bits 0..3, p = bits 4..7): as
 *              above (rodata 0x803B97A8 / AC) for placement; clip rows =
 *              height / 4, + height / 2 when slide > 0x803B97B0, + h/4 more
 *              on r == 1, where k 13 / 14 set the fill column
 *              ((f32 stat 0x80111310 / 0x80111414 [p*13 + car] - 0.75) /
 *              0x803B97B4 / B8 * (width - 1) / 15).
 *  0x803A4134  per-player list cells (j = bits 0..3, i = 4..7, p = 8..11):
 *              first call (bit 31 clear): with >= 3 players and p < 2 the
 *              text object 0x800EF5B0 (e, 0x803B85D8, 0); bit 31 set; only
 *              one player (p < 1) and mode != 2 lays the cell out (x 10,
 *              y = i * 2 * (h / 8) + 0x30, rows (2i + (j == 0)) * (h / 8)
 *              .. + h/8 - 1), else hide + off. Hidden while player p is
 *              not confirmed (== 1); j == 1: width column from f32
 *              0x803BA190 [p][i] * width - 1 (min 2), else width - 1.
 *  0x803A4340  one-player labels: text style 0xC, colour 1; per player not
 *              confirmed, 4 rows while exactly one player and mode != 2: the
 *              string 0x803B85E8 (language) measured for the row y, text
 *              0x800B71D4 (10, y, the label table entry 0x1A + row).
 *  0x803A44FC  per player whose 0x803B9B90 [p] == 1: the car name (style
 *              0x8C with one human of 0x80151AD0, else 0x45); in mode 2 the
 *              ghost list rows (0x803BA00C + 1 entries: "%d" labels and
 *              name / best time m:ss.mmm of 0x8015269C [i] or the default
 *              strings); confirmed: the waiting text (no other / one other
 *              unconfirmed player / several); else the stat rows of
 *              0x803BA050 [p] x 4 entries (ids 0x803BA060 + p * 0x4C): scaled
 *              text at the row slide, label table entry (0x80151AD0 == 1 ?
 *              +4 : +6) + id, and the value string of the id (jump table
 *              0x803B97C8: car table entries, the "%d" of 0x803B28B0 [p] + 1,
 *              the ghost names 0x8015269C..A4).
 *
 * fe10-mutate targets: cd3a6c,cd3da4,cd4134,cd4340,cd44fc ; funcs: hidden_test,fe_cd_colour,fe_cd_bars,fe_cd_cells,fe_cd_labels,cd_value,fe_cd_names */
#include "ported/rt/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
#define AF pp_af

#define NPL      0x8014A108u      /* s16 players */
#define GMODE    0x8014A110u      /* s32 game mode */
#define CONF     0x803BA028u      /* s8 [p] player confirmed */
#define CARIDX   0x803B9FD0u      /* s8 [p] car index */
#define SCR      0x803AF9A8u      /* per-player screen records, 0xB00 each */
#define VIEW     0x80150B70u      /* viewports, 0x98 each */
#define TEXTTAB  0x8017A4E0u      /* text table: +4 strings, +0xC header, +0x10 entries */

static u32 hide_q(u32 e, u32 a1) { return CI(0x80094F88u, "ii", "input_new_data_wrapper", 2, A(e), A(a1)); }
static void commit(u32 e) { CV(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, A(e)); }
static void proj(u32 p, u32 pos, u32 out)
{
    CV(0x800A6244u, "iiiii", "title_pos_calc", 5, A(p), A(pos), A(VIEW + 0x98u * p), A(0), A(out));
}
static s32 half(s32 v) { return v / 2; }

/* hide = !(lo < slide && slide < hi) || alpha == 0 (rodata lo / hi) */
static u32 hidden_test(u32 rec, u32 lo, u32 hi)
{
    f32 f0 = pp_ld_f32(rec + 8);
    u32 a1 = pp_ld_f32(lo) < f0;
    if (a1 != 0) {
        a1 = f0 < pp_ld_f32(hi);
        if (a1 != 0) return a1;
    }
    return pp_ld_u8(rec + 0x3C) == 0;
}

/* 0x803A3A6C (frame 0x48) */
u32 fe_cd_colour(u32 e)
{
    PP_FRAME_ROM(fp, 0x48);
    u32 v = pp_ld_u32(e + 0x2C);
    s32 p = (s32)(v & 0xF);
    u32 k = (v >> 16) & 0xFF;
    if (!(p < pp_ld_s16(NPL))) {
        hide_q(e, 1);
        pp_st_u32(e + 0x28, 0);
        return 1;
    }
    if (pp_ld_s8(CONF + (u32)p) != 0) {
        hide_q(e, 1);
        return 1;
    }
    u32 rec = SCR + (u32)p * 0xB00u + (k << 6);
    if (hide_q(e, hidden_test(rec, 0x803B97A0u, 0x803B97A4u)) != 0) return 1;
    proj((u32)p, rec + 0x4F0, fp + 0x34);
    s32 w = pp_ld_s16(e + 0x14);
    pp_st_s16(e + 0xE, (s16)(pp_ld_s16(fp + 0x34) - half(w)));
    s32 h = pp_ld_s16(e + 0x16);
    pp_st_s16(e + 0x10, (s16)(pp_ld_s16(fp + 0x36) - half(h)));
    pp_st_u8(e + 0x18, pp_ld_u8(rec + 0x3C));
    u32 base = (u32)p * 13u + (u32)pp_ld_s8(CARIDX + (u32)p);
    if (k == 7) {
        pp_st_u32(fp + 0x30, 0);
        pp_st_s32(fp + 0x38, pp_ld_s8(0x80111611u + base));
    } else if ((k << 6) == 0x200) {
        pp_st_u32(fp + 0x30, 1);
        pp_st_s32(fp + 0x38, pp_ld_s8(0x80111655u + base));
    } else if ((k << 6) == 0x240) {
        pp_st_u32(fp + 0x30, 2);
        pp_st_s32(fp + 0x38, pp_ld_s8(0x80111699u + base));
    }
    u32 j = pp_ld_u32(fp + 0x30);
    u32 c = pp_ld_u32(fp + 0x38);
    u32 src = 0x801226C0u + c * 4u;
    u32 dst = 0x803B9B60u + (u32)p * 12u + j * 4u;
    u8 r = pp_ld_u8(src), g = pp_ld_u8(src + 1), b = pp_ld_u8(src + 2);
    pp_st_u8(dst, r);
    pp_st_u8(dst + 1, g);
    pp_st_u8(dst + 2, b);
    pp_st_u8(dst + 3, pp_ld_u8(e + 0x18));
    u32 w2 = pp_ld_u32(e + 0x2C);
    pp_st_u32(e + 4, dst);
    pp_st_u32(e + 0x2C, (w2 & 0x0FFFFFFFu) | (c << 28));
    commit(e);
    return 1;
}

/* the fill column of a stat bar: ((stat - 0.75) / div * (width - 1)) / 15 */
static s16 bar_fill(u32 e, u32 stat, u32 dv)
{
    f32 f = (pp_ld_f32(stat) - 0.75f) / pp_ld_f32(dv);
    f = f * (f32)(pp_ld_s16(e + 0x14) - 1);
    return (s16)pp_f2i_s32(f / 15.0f);
}

/* 0x803A3DA4 (frame 0x40) */
u32 fe_cd_bars(u32 e)
{
    PP_FRAME_ROM(fp, 0x40);
    u32 v = pp_ld_u32(e + 0x2C);
    s32 p = (s32)((v >> 4) & 0xF);
    u32 r = v & 0xF;
    u32 k = v >> 16;
    if (!(p < pp_ld_s16(NPL))) {
        hide_q(e, 1);
        pp_st_u32(e + 0x28, 0);
        return 1;
    }
    if (pp_ld_s8(CONF + (u32)p) != 0) {
        hide_q(e, 1);
        return 1;
    }
    u32 rec = SCR + (u32)p * 0xB00u + (k << 6);
    if (hide_q(e, hidden_test(rec, 0x803B97A8u, 0x803B97ACu)) != 0) return 1;
    proj((u32)p, rec + 0x4F0, fp + 0x30);
    s32 w = pp_ld_s16(e + 0x14);
    s32 h = pp_ld_s16(e + 0x16);
    pp_st_s16(e + 0xE, (s16)(pp_ld_s16(fp + 0x30) - half(w)));
    s32 q = h / 4;
    pp_st_s16(e + 0x10, (s16)(pp_ld_s16(fp + 0x32) - half(q)));
    pp_st_s16(e + 0x20, 0);
    pp_st_s16(e + 0x22, (s16)(w - 1));
    pp_st_s16(e + 0x1C, 0);
    pp_st_s16(e + 0x1E, (s16)(q - 1));
    pp_st_u8(e + 0x18, pp_ld_u8(rec + 0x3C));
    if (pp_ld_f32(0x803B97B0u) < pp_ld_f32(rec + 8)) {
        s32 hh = half(h);
        pp_st_s16(e + 0x1C, (s16)(pp_ld_s16(e + 0x1C) + hh));
        pp_st_s16(e + 0x1E, (s16)(pp_ld_s16(e + 0x1E) + hh));
    }
    if (r == 1) {
        s32 a = pp_ld_s16(e + 0x1C), b = pp_ld_s16(e + 0x1E);
        pp_st_s16(e + 0x1C, (s16)(a + q));
        pp_st_s16(e + 0x1E, (s16)(b + q));
        u32 cell = (u32)p * 52u + (u32)(pp_ld_s8(CARIDX + (u32)p) * 4);
        if (k == 0xD) pp_st_s16(e + 0x22, bar_fill(e, 0x80111310u + cell, 0x803B97B4u));
        else if (k == 0xE) pp_st_s16(e + 0x22, bar_fill(e, 0x80111414u + cell, 0x803B97B8u));
    }
    commit(e);
    return 1;
}

/* 0x803A4134 (frame 0x28) */
u32 fe_cd_cells(u32 e)
{
    PP_FRAME_ROM(fp, 0x28);
    (void)fp;
    u32 v = pp_ld_u32(e + 0x2C);
    u32 i = (v >> 4) & 0xF;
    s32 p = (s32)((v >> 8) & 0xF);
    u32 j = v & 0xF;
    if ((v >> 31) == 0) {
        if (!(pp_ld_s16(NPL) < 3) && p < 2) {
            CV(0x800EF5B0u, "iii", "func_800EF5B0", 3, A(e), A(0x803B85D8u), A(0));
            v = pp_ld_u32(e + 0x2C);
        }
        pp_st_u32(e + 0x2C, v | 0x80000000u);
        s32 n = pp_ld_s16(NPL);
        if (p < n && n == 1 && pp_ld_u32(GMODE) != 2) {
            s32 h8 = pp_ld_s16(e + 0x16) / 8;
            pp_st_s16(e + 0xE, 10);
            pp_st_s16(e + 0x10, (s16)((s32)(i * 2u) * h8 + 0x30));
            pp_st_s16(e + 0x20, 0);
            pp_st_s16(e + 0x1C, (s16)((s32)(i * 2u + (j == 0)) * h8));
            pp_st_s16(e + 0x1E, (s16)(pp_ld_s16(e + 0x1C) + h8 - 1));
        } else {
            hide_q(e, 1);
            pp_st_u32(e + 0x28, 0);
            return 1;
        }
    }
    if (hide_q(e, pp_ld_s8(CONF + (u32)p) == 1) != 0) return 1;
    if (j == 1) {
        f32 f = pp_ld_f32(0x803BA190u + (u32)p * 16u + i * 4u) * (f32)pp_ld_s16(e + 0x14);
        pp_st_s16(e + 0x22, (s16)pp_f2i_s32(f - 1.0f));
        s32 c = pp_ld_s16(e + 0x22);
        if (c < 2) pp_st_s16(e + 0x22, 2);
        else pp_st_s16(e + 0x22, (s16)c);
    } else {
        pp_st_s16(e + 0x22, (s16)(pp_ld_s16(e + 0x14) - 1));
    }
    commit(e);
    return 1;
}

/* 0x803A4340 (frame 0x70) */
u32 fe_cd_labels(u32 e)
{
    PP_FRAME_ROM(fp, 0x70);
    pp_st_u32(fp + 0x70, e);
    CV(0x800B65B4u, "f", "render_helper", 1, AF(0.0f));
    (void)CI(0x800B42F0u, "i", "object_create", 1, A(0xC));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    s32 n = pp_ld_s16(NPL);
    u32 conf = CONF;
    for (s32 pl = 0; pl < n; pl++, conf++) {
        if (pp_ld_s8(conf) == 1) continue;
        for (u32 row = 0; row != 4; row++) {
            if (!(pl < n)) continue;
            if (n != 1) continue;
            if (pp_ld_u32(GMODE) == 2) continue;
            u32 lang = (u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1);
            pp_st_u32(fp + 0x10, 1);
            u32 o = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x803B85E8u), A(fp + 0x66), A(0), A(lang), A(1));
            s32 y = (s32)(row * 2u) * ((s32)pp_ld_u16(o + 0x12) / 8) + 0x30;
            s32 d = (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
            u32 str = pp_ld_u32(pp_ld_u32(TEXTTAB + 0x10) + pp_ld_u16(pp_ld_u32(TEXTTAB + 0xC) + 0x1A) * 4u + row * 4u);
            CV(0x800B71D4u, "iii", "state_utility", 3, A(0xA), A((u32)(s32)(s16)(y - d)), A(str));
            n = pp_ld_s16(NPL);
        }
    }
    CV(0x800B65B4u, "f", "render_helper", 1, AF(-1.0f));
    return 1;
}

/* text s at (x measured by 0x800B71A0, y) */
static void put_text(u32 s, s32 x, s32 y)
{
    s32 v = (s32)CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s), A((u32)(s32)(s16)x));
    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)v), A((u32)(s32)(s16)y), A(s));
}

/* 0x800BE6A4 (buf, the ghost name +0xA, else the text table's default) */
static u32 ghost_name(u32 fp, u32 slot)
{
    u32 g = pp_ld_u32(slot);
    if (g != 0) {
        (void)CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(fp + 0xDC), A(pp_ld_u32(g) + 0xA));
    } else {
        u32 t = pp_ld_u32(pp_ld_u32(TEXTTAB + 0x10) + pp_ld_u16(pp_ld_u32(TEXTTAB + 0xC) + 0x1E) * 4u);
        (void)CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(fp + 0xDC), A(t));
    }
    return fp + 0xDC;
}

/* the text-table entry: header word hw + the s8 byte at b */
static u32 tab_entry(u32 hw, u32 b)
{
    u32 c = (u32)(s32)pp_ld_s8(b);
    return pp_ld_u32(pp_ld_u32(TEXTTAB + 0x10) + c * 4u + pp_ld_u16(pp_ld_u32(TEXTTAB + 0xC) + hw) * 4u);
}

/* the value string of stat id s4 (jump table 0x803B97C8), 0 = none */
static u32 cd_value(u32 fp, u32 s4, u32 s3)
{
    u32 base = s3 * 13u + (u32)pp_ld_s8(CARIDX + s3);
    if (s4 >= 0x13) return 0;
    switch (s4) {
    case 0: return pp_ld_u32(0x80110D70u + (u32)(pp_ld_s8(CARIDX + s3) * 4));
    case 1: return tab_entry(8, 0x80110E85u + base);
    case 2: return tab_entry(0xA, 0x80111049u + base);
    case 3: return tab_entry(0xC, 0x8011108Du + base);
    case 4: return tab_entry(0xE, 0x801111A9u + base);
    case 5: return tab_entry(0x10, 0x8011123Du + base);
    case 6: return tab_entry(0x12, 0x80111299u + base);
    case 10: return tab_entry(0x18, 0x8012E67Cu + s3);
    case 11: return tab_entry(0x14, 0x80111589u + base);
    case 12: return tab_entry(0x16, 0x801115CDu + base);
    case 15:
        CV(0x800B4360u, "iii", "sprintf_wrapper", 3, A(fp + 0xDC), A(0x803B862Cu),
           A((u32)(pp_ld_s16(0x803B28B0u + s3 * 2u) + 1)));
        return fp + 0xDC;
    case 16: return ghost_name(fp, 0x8015269Cu);
    case 17: return ghost_name(fp, 0x801526A0u);
    case 18: return ghost_name(fp, 0x801526A4u);
    default: return 0;
    }
}

/* 0x803A44FC (frame 0x138) */
u32 fe_cd_names(u32 e)
{
    PP_FRAME_ROM(fp, 0x138);
    pp_st_u32(fp + 0x138, e);
    s32 v1 = pp_ld_s16(NPL);
    if (v1 <= 0) return 1;
    f32 f30 = pp_ld_f32(0x803B97BCu), f28 = pp_ld_f32(0x803B97C0u), f26 = pp_ld_f32(0x803B97C4u);
    u32 s5 = TEXTTAB;
    u32 v0 = 0x803B9B90u;
    u32 s98 = 0;
    for (u32 s3 = 0; (s32)s3 < v1; s3++, v0 += 4u, s98 += 4u) {
        if (pp_ld_u32(v0) != 1) continue;
        f32 f22 = pp_ld_f32(0x803B25ACu);
        u32 conf = CONF + s3;
        u32 s6 = 0x8014A118u + s3 * 0x4Cu;
        if (!(pp_ld_s16(0x80151AD0u) < 2)) f22 = f22 * 0.5f;
        CV(0x800B65B4u, "f", "render_helper", 1, AF(0.0f));
        CV(0x800B669Cu, "ii", "func_800B669C", 2, A(1), A(1));
        u32 s4 = 0x45;
        if (pp_ld_s16(0x80151AD0u) == 1) {
            s4 = 0x8C;
            (void)CI(0x800B42F0u, "i", "object_create", 1, A(0xD));
        } else {
            (void)CI(0x800B42F0u, "i", "object_create", 1, A(0xC));
        }
        proj(s3, SCR + s3 * 0xB00u + 0x9B0u, fp + 0xD8);
        s32 s1 = pp_ld_s16(fp + 0xD8), s2 = pp_ld_s16(fp + 0xDA);
        u32 s0 = pp_ld_u32(pp_ld_u32(s6 + 0x48)) + 0x14;
        CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
        CV(0x800BE9A0u, "iiii", "music_fade", 4, A((u32)(s32)(s16)s1), A((u32)(s32)(s16)s2), A((u32)(s32)(s16)s4), A(s0));
        CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(1));
        if (pp_ld_u32(GMODE) == 2 && !(pp_ld_s8(0x803BA00Cu) + 1 < 2)) {
            /* the ghost list rows */
            u32 vw = 0x80150C08u, gs = 0x8015269Cu, cw = 4;
            u32 g;
            for (g = 1; ; g++, cw += 4u, vw += 0x98u, gs += 4u) {
                pp_st_u32(fp + 0x8C, cw);
                proj(g, 0x803B0358u, fp + 0xD8);
                s1 = pp_ld_s16(fp + 0xD8); s2 = pp_ld_s16(fp + 0xDA);
                CV(0x800B4360u, "iii", "sprintf_wrapper", 3, A(fp + 0xDC), A(0x803B85F8u), A(g));
                CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                put_text(fp + 0xDC, s1, s2);
                f32 y0 = pp_ld_f32(0x803B035Cu), x0 = pp_ld_f32(0x803B0358u), z0 = pp_ld_f32(0x803B0360u);
                f32 ny = -y0 * 0.5f;
                pp_st_f32(fp + 0xC4, x0);
                pp_st_f32(fp + 0xC8, ny);
                pp_st_f32(fp + 0xCC, z0);
                CV(0x800A6244u, "iiiii", "title_pos_calc", 5, A(g), A(fp + 0xC4), A(vw), A(0), A(fp + 0xD8));
                u32 gh = pp_ld_u32(gs);
                s1 = pp_ld_s16(fp + 0xD8); s2 = pp_ld_s16(fp + 0xDA);
                if (gh == 0) {
                    if (pp_ld_u32(0x803AF980u) == 0) s0 = pp_ld_u32(pp_ld_u32(s5 + 4) + 0x384);
                    else s0 = pp_ld_u32(pp_ld_u32(s5 + 4) + 0x380);
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                    put_text(s0, s1, s2);
                } else {
                    s0 = pp_ld_u32(gh) + 0xA;
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(pp_ld_u32(0x801146ACu + cw)));
                    s32 x = (s16)s1;
                    put_text(s0, x, s2);
                    s2 += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
                    f32 t = pp_ld_f32(pp_ld_u32(pp_ld_u32(gs)) + 0x20);
                    s32 sec = pp_f2i_s32(t);
                    s32 ms = pp_f2i_s32(t * 1000.0f) % 1000;
                    pp_st_s32(fp + 0x10, ms);
                    CV(0x800B4360u, "iiiii", "sprintf_wrapper", 5, A(fp + 0xDC), A(0x803B8604u), A((u32)(sec / 60)),
                       A((u32)(sec % 60)), A((u32)ms));
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                    put_text(fp + 0xDC, x, s2);
                }
                if (pp_ld_s8(0x803BA00Cu) < (s32)(g + 1)) break;
            }
        }
        if (pp_ld_s8(conf) != 0) {
            /* confirmed: the waiting text */
            pp_st_u32(fp + 0xAC, pp_ld_u32(0x803B3048u));
            pp_st_u32(fp + 0xB0, pp_ld_u32(0x803B304Cu));
            pp_st_u32(fp + 0xB4, pp_ld_u32(0x803B3050u));
            proj(s3, fp + 0xAC, fp + 0xD8);
            s1 = pp_ld_s16(fp + 0xD8);
            s32 d = (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
            s32 n = pp_ld_s16(NPL);
            s2 = pp_ld_s16(fp + 0xDA) - d;
            u32 cnt = 0, other = 0;
            for (s32 o = 0; o < n; o++)
                if ((s32)s3 != o && pp_ld_s8(CONF + (u32)o) == 0) { other = (u32)o; pp_st_u32(fp + 0xBC, other); cnt++; }
            s32 x;
            if (cnt == 0) {
                s2 += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
                s0 = 0x803B8618u;
                CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                x = (s16)s1;
            } else {
                s0 = pp_ld_u32(pp_ld_u32(s5 + 4) + 0x25C);
                CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                x = (s16)s1;
                put_text(s0, x, s2);
                s2 += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
                if (cnt == 1) {
                    other = pp_ld_u32(fp + 0xBC);
                    u32 rec = 0x8014A118u + other * 0x4Cu;
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(pp_ld_u32(0x801146ACu + other * 4u)));
                    s0 = pp_ld_u32(pp_ld_u32(rec + 0x48)) + 0x14;
                } else {
                    s0 = pp_ld_u32(pp_ld_u32(s5 + 4) + 0x7C);
                }
            }
            put_text(s0, x, s2);
            CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
            CV(0x800ED66Cu, "f", "func_800ED66C", 1, AF(-1.0f));
        } else {
            /* the stat rows */
            u32 cntp = 0x803BA050u + s98;
            if (pp_ld_s16(0x80151AD0u) == 1) (void)CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
            else (void)CI(0x800B42F0u, "i", "object_create", 1, A(0xC));
            if (pp_ld_s32(cntp) > 0) {
                u32 scr = SCR + s3 * 0xB00u;
                u32 cnt = 0x803BA050u + s3 * 4u;
                u32 ids = 0x803BA060u + s3 * 0x4Cu;
                s32 s7 = 0;
                s32 lim;
                do {
                    u32 id = pp_ld_u32(ids);
                    u32 row = scr + (id << 6);
                    f32 f0 = pp_ld_f32(row + 8);
                    u32 al;
                    if (f26 < f0 && f0 < f28) { lim = pp_ld_s32(cnt) * 4; goto next; }
                    al = pp_ld_u8(row + 0x3C);
                    if (al == 0) { lim = pp_ld_s32(cnt) * 4; goto next; }
                    {
                        f32 f12 = (f32)(s32)al;
                        f32 f20 = 45.0f * f22 * 300.0f;
                        CV(0x800ED66Cu, "f", "func_800ED66C", 1, AF(f12));
                        u32 a0 = pp_ld_u32(0x801146BCu), a1 = pp_ld_u32(0x801146C0u);
                        pp_st_u32(fp + 0, a0);
                        pp_st_u32(fp + 4, a1);
                        CV(0x800BEA3Cu, "ii", "func_800BEA3C", 2, A(a0), A(a1));
                        if (pp_ld_f32(row + 8) < f30) CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                        else CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0x16));
                        CV(0x800F6928u, "f", "func_800F6928", 1, AF(pp_ld_f32(row + 0x38) - 10.0f));
                        proj(s3, row + 0x30, fp + 0xD8);
                        f32 sh = f20 / pp_ld_f32(0x803B25C0u);
                        s2 = pp_ld_s16(fp + 0xDA);
                        s1 = pp_f2i_s32((f32)pp_ld_s16(fp + 0xD8) - sh);
                        u32 hw = pp_ld_s16(0x80151AD0u) == 1 ? 4u : 6u;
                        s0 = pp_ld_u32(pp_ld_u32(s5 + 0x10) + pp_ld_u16(pp_ld_u32(s5 + 0xC) + hw) * 4u + id * 4u);
                        CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)s1), A((u32)(s32)(s16)s2), A(s0));
                        s0 = cd_value(fp, id, s3);
                        if (s0 != 0) {
                            f20 = 50.0f * f22 * 300.0f;
                            proj(s3, row + 0x4F0, fp + 0xD8);
                            sh = f20 / pp_ld_f32(0x803B25C0u);
                            s2 = pp_ld_s16(fp + 0xDA);
                            s1 = pp_f2i_s32((f32)pp_ld_s16(fp + 0xD8) - sh);
                            CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)s1), A((u32)(s32)(s16)s2), A(s0));
                        }
                        lim = pp_ld_s32(cnt) * 4;
                    }
                next:
                    s7 += 4;
                    ids += 4u;
                } while (s7 < lim);
            }
            CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
            CV(0x800ED66Cu, "f", "func_800ED66C", 1, AF(-1.0f));
            CV(0x800B65B4u, "f", "render_helper", 1, AF(-1.0f));
        }
        v1 = pp_ld_s16(NPL);
    }
    return 1;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_colour(const PPArg *a) { RET0; r.i = fe_cd_colour(a[0].v.i); return r; }
static PPRet t_bars(const PPArg *a) { RET0; r.i = fe_cd_bars(a[0].v.i); return r; }
static PPRet t_cells(const PPArg *a) { RET0; r.i = fe_cd_cells(a[0].v.i); return r; }
static PPRet t_labels(const PPArg *a) { RET0; r.i = fe_cd_labels(a[0].v.i); return r; }
static PPRet t_names(const PPArg *a) { RET0; r.i = fe_cd_names(a[0].v.i); return r; }
static const PPPortInfo cd_803A3A6C = { "fe_cd_colour", 0x803A3A6Cu, "i", 'i', 32, t_colour, 'A' };
static const PPPortInfo cd_803A3DA4 = { "fe_cd_bars", 0x803A3DA4u, "i", 'i', 32, t_bars, 'A' };
static const PPPortInfo cd_803A4134 = { "fe_cd_cells", 0x803A4134u, "i", 'i', 32, t_cells, 'A' };
static const PPPortInfo cd_803A4340 = { "fe_cd_labels", 0x803A4340u, "i", 'i', 32, t_labels, 'A' };
static const PPPortInfo cd_803A44FC = { "fe_cd_names", 0x803A44FCu, "i", 'i', 32, t_names, 'A' };
const PPPortInfo *const fe10_cardraw_entries[] = { &cd_803A3A6C, &cd_803A3DA4, &cd_803A4134, &cd_803A4340, &cd_803A44FC, NULL };

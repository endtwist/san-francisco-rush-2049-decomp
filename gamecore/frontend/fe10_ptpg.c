/* gamecore/frontend/fe10_ptpg.c — lane b13a "playthrough" (docs/095): the RECORDS / TOTALS screen's
 * page draw callback 0x803AD57C and the page drawers it owns, ovl1 (front-end overlay, image A,
 * origin 'A'), hand-ported 1:1 from the ROM disassembly (tools/playable/mdis.py ADDR fn --dump
 * gamecore/frontend/fixtures/mainmenu.bin.gz). Every ROM store and call is kept in ROM order; every
 * value is read from the mirror (no ROM data compiled in; the jump tables 0x803B998C / 0x803B9928 /
 * 0x803B9948 / 0x803B98B8 are switch statements). The drawers use the caller's s / fp registers
 * unsaved (their caller 0x803AD57C saves them), which is not observable.
 *
 * Common words: G = 0x8017A4E0 (G+4 the string struct, G+0xC the language-index struct (u16 per
 * page), G+0x10 the string-pointer table): LABEL(off, k) = *(G[0x10] + 4 * u16 *(G[0xC] + off) + 4k).
 * 0x803BA800 = the Controller Pak record set (0: the RAM records 0x80150F88.. / 0x80151410.. /
 * 0x80151578..), s8 0x803BA858 = the TRACK row value, 0x803BA880 = the STATS row value, the page
 * index = *(0x803BA818 + 4 * STATS). The record base of the selected track:
 *   v = s8 0x803BA858, t = v / 2 (toward zero) + (v & 1 ? 6 : 0) (forward / mirror track),
 *   pak ? **(*(pak) + 0x2C) + 0x60 t + 0x8C : 0x60 t + 0x80150F88.
 *
 * 0x803AD57C (a0 = the blit, saved only in the caller's home slot; returns 1): render_helper (0.0f);
 *   page mode 0x803BA804: 0 -> 0x803AA3D8; 1 -> the TOTALS page: 0x800B669C (1, 1), the title at the
 *   projection (0x800A6244) of 0x803B6398, 0x800F6928 (*0x803B63A0 - 10), colour 1, font 13, colour 1,
 *   the pak's name (*pak + 0x14) or *(G[4] + 0x2C0) clipped (0x800BE9A0) at that point, 0x800B669C (0, 1),
 *   0x800B3F50, font 11; the two selector rows TRACK / STATS (records 0x803B5F28 + 0x40 k, k = 0, 1):
 *   hidden while (f32 *0x803B9980 < +0x2C8 < *0x803B9984) or alpha u8 +0x2FC == 0; else fade
 *   0x800ED66C (alpha), the shadow pair 0x801146BC / C0 (0x800BEA3C) and colour 1 (+0x2C8 < *0x803B9988)
 *   or 0x16, 0x800F6928 (+0x2F8 - 10), the label LABEL(0x66, k) at the projection of +0x2F0 shifted by
 *   35 * f*0x803B64E8 * 300 / f*0x803B64FC px, the value at the projection of 0x803B6318 shifted by 55 *
 *   (same): TRACK: STATS 4 -> sprintf ("%s.." 0x803B8AD8, LABEL(0x58, s8 0x803BA860), *(G[4] + 0xA8)),
 *   STATS 5 -> *(G[4] + 0x2C0), else the track name *(0x8011A8D8 + 4 t') (t' = v < 13 ? v / 2 : v - 6),
 *   for odd v < 12 through sprintf (0x803B8AE0, name, *(G[4] + 0x18)); STATS: LABEL(0x68, page index).
 *   Then 0x800B669C (0, 3), 0x800ED66C (-1), render_helper (0.0f) and the page: 0 0x803AD0D4, 1..3
 *   0x803ACF5C (s4 = 0..2), 4 0x803ACD5C, 5 0x803ACA94, 6 inline (ten best-score rows: "%s" 0x803B8B60
 *   LABEL(0x4A, k) right-aligned at x 0x6E / 0xFA - 4, "%d" 0x803B8B64 the record word +0x14 + 4k at +4,
 *   then the frame 0x800B39BC (*0x803B6530, 0x14, 0x56, 0x12C, 5 h + 0x5E)), 7..12 0x803AC7F4,
 *   0x803AC54C, 0x803ABEC8, 0x803AB848, 0x803AB5FC, 0x803AAF0C (not this file), then 0x800B669C (0, 3).
 *   Last render_helper (-1.0f). Mode not 0 / 1: only the two render_helper calls.
 * 0x803AA3D8 (the RECORDS list): title *(G[4] + 0xBC) centred at the projection of 0x803B6398; mode
 *   s8 0x803BA84D == 1: the "erase" dialog (pak name sprintf'd with *(G[4]+0x23C) or *(G[4]+0x240), box
 *   0x800B39BC / 0x800BE078 sized by 0x800BDEBC, YES / NO = LABEL(0x30, 0 / 1) coloured by s8
 *   0x803BA850); s8 0x803BA854 == 1: the same box with *(G[4]+0x248) / +0x24C; else eleven rows
 *   (records 0x803B5F28 + 0x40 k, node +0x30): frame, 0x800F6928 (+0x38 - 10), the row label x (row kind
 *   +0 == 11: projected x; 9: x - 65 s; else x - 45 s, s = f*0x803B64E8 * 300 / f*0x803B64FC) and value x
 *   (projection of 0x803B62D8 - 25 s for row 1, 0x803B6298 - 45 s else); the cursor row 0x803BA808
 *   (3..10) also the marker 0x803B6270 / 0x803B62A4; visible rows (not inside (*0x803B98B4,
 *   *0x803B98B0), alpha +0x3C != 0): fade, shadow, colour (+8 < *0x803B98AC: 1 else 0x16), row 0
 *   LABEL(0x64, 0), row 1 LABEL(0x64, 1) and *(0x8011EAD0 + 4 s8 0x803B65A4), row 2 one of five strings
 *   by *(0x803BA830 + 4 s8 0x803B65A4) + 4 (G[4] + 0x294 / 2A4 / 298 / 2A0 / 250) centred, rows 3..10
 *   the k-th pak note of the current player (list 0x8012E6E0, or the pak list walked both ways from
 *   the cursor) clipped (0x800BE9A0, width 0x62; mode_byte_set 0 when wider than 0x8C).
 * 0x803AC330 (a0 = buffer, f12 = seconds; implicit, not o32): 0 -> 0x800BE6A4 (buf, 0x803B8BF4);
 *   else f -> f32 0x803BA90C and sprintf (buf, 0x803B8C00, (u32)(f / 60) % 100, (u32) f % 60,
 *   (u32)(f * 1000) % 1000) (IDO float->unsigned, pp_f2i_u32).
 * 0x803ACF5C (s4 = 0..2: the lap / race / best-lap page): 0x800B669C (1, 3), LABEL(0x36, s4) at
 *   (0xA0, 0x5A), five times (0x803AC330 of the record f32 +4 + 20 s4 + 4 k) centred, frame (0x64,
 *   0x56, 0xDC, 6 h + 0x5E).
 * 0x803ACD5C (three counters of the pak / RAM block 0x80151578 + 12 v - 0x90): labels LABEL(0x3A, k)
 *   right-aligned at 0xBE - 4, values "%d" (0x803B8B28 / 2C / 30, u16 +4 / +6 / +8) at 0xBE + 4,
 *   frame (0x50, 0x56, 0xF0, y + 4).
 * 0x803ACA94 (eight stats of the block 0x80151410 + 64 v - 0x500; rows 4 / 5 never, 6 / 7 only with a
 *   pak): LABEL(0x3C, k) / "%..." 0x803B8B38.. of +4 / 8 / C (word), +0x10 / +0x12 (u16), +0x14,
 *   0x800B78A4 (u16 +0x3C & 0xFF / & 0xFF00, 16); frame (0x50, 0x56, 0xF0, h * rows + 0x5E).
 * 0x803AD0D4 (the TOTALS page, fourteen rows of the track record): times through 0x803AC330 (+0x40,
 *   +0x40 / u16 +0x44), u16 counters +0x44..+0x54 (0x803B8AE8..), the word +0x58 as %d.%d (x 10 / 6
 *   when s8 0x80146111: km/h), 0x800B78A4 of u16 +0x5C; rows 12 / 13 only with a pak, row 10 never;
 *   row 11's label is LABEL(0x38, 14) when s8 0x80146111.
 *
 * fe10-mutate targets: pgpage,pglist,pgtime,pglaps,pgcounts,pgstats,pgtotals,pgp7,pgp8,pgp11,pgp9,pgp10,pgp12 ; funcs: fe_records_page,fe_records_list,fe_records_time,fe_records_laps,fe_records_counts,fe_records_stats,fe_records_totals,label,shadow,proj,u2f,track_rec,frame_box,rec_block,pg_scale,list_box,list_note,fe_records_p7,fe_records_p8,fe_records_p11,str_w,p11_line,fe_records_p9,bits16,fe_records_p10,wline,fe_records_p12,cline,line_h,p12_list */
#include "ported/rt/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
#define AF pp_af
#define S16(v) ((u32)(s32)(s16)(v))

#define G        0x8017A4E0u
#define PAK      0x803BA800u
#define SCRN     0x80150B70u

static u32 label(u32 off, u32 k)
{
    u32 tab = pp_ld_u32(G + 0x10);
    return pp_ld_u32(tab + 4u * pp_ld_u16(pp_ld_u32(G + 0xC) + off) + 4u * k);
}

/* 0x800BEA3C with the shadow pair (two words by value, also in the ROM's home slots sp+0 / sp+4) */
static void shadow(u32 fp)
{
    u32 a0 = pp_ld_u32(0x801146BCu), a1 = pp_ld_u32(0x801146C0u);
    pp_st_u32(fp + 0, a0);
    pp_st_u32(fp + 4, a1);
    CV(0x800BEA3Cu, "ii", "func_800BEA3C", 2, A(a0), A(a1));
}

/* title_pos_calc 0x800A6244 (0, node, 0x80150B70, 0, out); the out pointer is also the ROM's sp+0x10 */
static void proj(u32 fp, u32 node, u32 out)
{
    pp_st_u32(fp + 0x10, out);
    CV(0x800A6244u, "iiiii", "func_800A6244", 5, A(0), A(node), A(SCRN), A(0), A(out));
}

/* IDO u32 -> f32: cvt.s.w, + 2^32 when negative */
static f32 u2f(u32 v)
{
    f32 f = (f32)(s32)v;
    if ((s32)v < 0) f = f + 4294967296.0f;
    return f;
}

/* the selected track's record (0x60-byte records, forward t / mirror t + 6) */
static u32 track_rec(void)
{
    s32 v = pp_ld_s8(0x803BA858u);
    s32 t = v / 2;
    if (v & 1) t += 6;
    u32 off = (u32)t * 0x60u;
    u32 p = pp_ld_u32(PAK);
    if (p != 0) return pp_ld_u32(pp_ld_u32(pp_ld_u32(p) + 0x2C)) + off + 0x8Cu;
    return off + 0x80150F88u;
}

/* the 0x40-byte stat block of the selected track (0x803ACA94 / page 6) */
static u32 rec_block(void)
{
    u32 p = pp_ld_u32(PAK);
    s32 v = pp_ld_s8(0x803BA858u);
    if (p != 0) return pp_ld_u32(pp_ld_u32(pp_ld_u32(p) + 0x2C)) + (u32)v * 64u + 0xCu;
    return ((u32)v * 64u - 0x500u) + 0x80151410u;
}

/* frame 0x800B39BC (*0x803B6530, a1, a2, a3, h) with h also the ROM's sp+0x10 */
static void frame_box(u32 fp, u32 a1, u32 a2, u32 a3, u32 h)
{
    pp_st_u32(fp + 0x10, h);
    CV(0x800B39BCu, "iiiii", "crowd_cheer_play", 5, A(pp_ld_u32(0x803B6530u)), A(a1), A(a2), A(a3), A(h));
}

/* the projected x shifted left by c * k1 * 300 / k2 (the ROM's single-precision order) */
static s32 pg_scale(f32 c, s32 x)
{
    f32 m = c * pp_ld_f32(0x803B64E8u);
    m = m * 300.0f;
    m = m / pp_ld_f32(0x803B64FCu);
    f32 xf = (f32)x;
    return pp_f2i_s32(xf - m);
}

/* ---- 0x803AC330 ---------------------------------------------------------------------------- */
void fe_records_time(u32 buf, f32 f)
{
    PP_FRAME_ROM(fp, 0x20);
    if (f == 0.0f) {
        CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(buf), A(0x803B8BF4u));
        return;
    }
    pp_st_f32(0x803BA90Cu, f);
    f32 q = f / 60.0f;
    u32 a2 = pp_f2i_u32(q) % 100u;
    u32 a3 = pp_f2i_u32(f) % 60u;
    f32 ms = f * 1000.0f;
    u32 t8 = pp_f2i_u32(ms) % 1000u;
    pp_st_u32(fp + 0x10, t8);
    CV(0x800B4360u, "iiiii", "fcvt_wrapper", 5, A(buf), A(0x803B8C00u), A(a2), A(a3), A(t8));
}

static void time_call(u32 fp, u32 buf, f32 f)
{
    pp_st_u32(fp + 8, 0);
    CV(0x803AC330u, "if", "fe_records_time", 2, A(buf), AF(f));
}

/* ---- 0x803ACF5C ---------------------------------------------------------------------------- */
void fe_records_laps(u32 s4)
{
    PP_FRAME_ROM(fp, 0x70);
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(1), A(3));
    u32 s3 = track_rec();
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    CV(0x800B71D4u, "iii", "state_utility", 3, A(0xA0), A(0x5A), A(label(0x36, s4)));
    s32 s2 = (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0) + 0x5A;
    CI(0x800B42F0u, "i", "object_create", 1, A(2));
    u32 s1 = s3 + s4 * 20u;
    for (u32 s0 = 0; s0 != 0x14; s0 += 4, s1 += 4) {
        time_call(fp, fp + 0x30, pp_ld_f32(s1 + 4));
        CV(0x800B71D4u, "iii", "state_utility", 3, A(0xA0), A(S16(s2)), A(fp + 0x30));
        s2 += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    }
    u32 h = CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    frame_box(fp, 0x64, 0x56, 0xDC, h * 6u + 0x5Eu);
}

/* ---- 0x803ACD5C ---------------------------------------------------------------------------- */
void fe_records_counts(void)
{
    PP_FRAME_ROM(fp, 0x70);
    u32 p = pp_ld_u32(PAK), s3;
    s32 v = pp_ld_s8(0x803BA858u);
    if (p != 0) s3 = pp_ld_u32(pp_ld_u32(pp_ld_u32(p) + 0x2C)) + (u32)v * 12u + 0x57Cu;
    else s3 = ((u32)v * 12u - 0x90u) + 0x80151578u;
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 x = pp_ld_u32(fp + 0x68);            /* the ROM's fp / s6, set on the first row */
    s32 y = pp_ld_s32(fp + 0x64);
    u32 s5 = 0;
    for (u32 s1 = 0; s1 != 3; s1++, s5 += 4) {
        if (s1 == 0) { x = 0xBE; y = 0x5A; }
        u32 s0 = pp_ld_u32(pp_ld_u32(G + 0x10) + 4u * pp_ld_u16(pp_ld_u32(G + 0xC) + 0x3A) + s5);
        u32 s7 = S16(x + 4);
        u32 lx = CI(0x800B7170u, "ii", "sound_pitch_diff_calc", 2, A(s0), A(S16(x - 4)));
        u32 s4 = S16(y);
        CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(lx)), A(s4), A(s0));
        if (s1 == 0) CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(fp + 0x34), A(0x803B8B28u), A(pp_ld_u16(s3 + 4)));
        else if (s1 == 1) CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(fp + 0x34), A(0x803B8B2Cu), A(pp_ld_u16(s3 + 6)));
        else if (s1 == 2) CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(fp + 0x34), A(0x803B8B30u), A(pp_ld_u16(s3 + 8)));
        else if (s1 == 3) CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(fp + 0x34), A(0x803B8B34u), A(pp_ld_u16(s3 + 0xA)));
        CV(0x800B71D4u, "iii", "state_utility", 3, A(s7), A(s4), A(fp + 0x34));
        y += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    }
    pp_st_u32(fp + 0x68, x);
    frame_box(fp, 0x50, 0x56, 0xF0, (u32)y + 4);
}

/* ---- 0x803ACA94 ---------------------------------------------------------------------------- */
void fe_records_stats(void)
{
    PP_FRAME_ROM(fp, 0x80);
    u32 s3 = rec_block();
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 s7 = 0;
    u32 x = pp_ld_u32(fp + 0x78);
    s32 y = pp_ld_s32(fp + 0x74);
    u32 s2 = fp + 0x40;
    for (u32 s1 = 0; s1 != 8; s1++) {
        if (s1 == 0) { x = 0xBE; y = 0x5A; }
        else if (s1 == 4 || s1 == 5) continue;
        else if ((s1 == 6 || s1 == 7) && pp_ld_u32(PAK) == 0) continue;
        u32 s0 = pp_ld_u32(pp_ld_u32(G + 0x10) + 4u * pp_ld_u16(pp_ld_u32(G + 0xC) + 0x3C) + 4u * s1);
        u32 s6 = S16(x + 4);
        u32 lx = CI(0x800B7170u, "ii", "sound_pitch_diff_calc", 2, A(s0), A(S16(x - 4)));
        u32 s4 = S16(y);
        CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(lx)), A(s4), A(s0));
        switch (s1) {
        case 0: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B38u), A(pp_ld_u32(s3 + 4))); break;
        case 1: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B3Cu), A(pp_ld_u32(s3 + 8))); break;
        case 2: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B40u), A(pp_ld_u32(s3 + 0xC))); break;
        case 3: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B44u), A(pp_ld_u16(s3 + 0x10))); break;
        case 4: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B48u), A(pp_ld_u16(s3 + 0x12))); break;
        case 5: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B4Cu), A(pp_ld_u32(s3 + 0x14))); break;
        case 6: {
            u32 r = CI(0x800B78A4u, "ii", "func_800B78A4", 2, A(pp_ld_u16(s3 + 0x3C) & 0xFFu), A(0x10));
            CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B50u), A(r));
            break;
        }
        case 7: {
            u32 r = CI(0x800B78A4u, "ii", "func_800B78A4", 2, A(pp_ld_u16(s3 + 0x3C) & 0xFF00u), A(0x10));
            CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B58u), A(r));
            break;
        }
        }
        CV(0x800B71D4u, "iii", "state_utility", 3, A(s6), A(s4), A(s2));
        y += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
        s7++;
    }
    pp_st_u32(fp + 0x78, x);
    pp_st_s32(fp + 0x74, y);
    u32 h = CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    frame_box(fp, 0x50, 0x56, 0xF0, h * s7 + 0x5Eu);
}

/* ---- 0x803AD0D4 ---------------------------------------------------------------------------- */
void fe_records_totals(void)
{
    PP_FRAME_ROM(fp, 0x90);
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    u32 s3 = track_rec();
    u32 spd = pp_ld_u32(s3 + 0x58);
    if (pp_ld_s8(0x80146111u) != 0) spd = (spd * 10u) / 6u;
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    u32 h = CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    frame_box(fp, 0xC, 0x56, 0x134, h * 8u + 0x5Eu);
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 x = pp_ld_u32(fp + 0x84);
    s32 y = pp_ld_s32(fp + 0x80);
    u32 s2 = fp + 0x4C;
    for (u32 s1 = 0; s1 != 0xE; s1++) {
        if (s1 == 0) { x = 0x64; y = 0x5A; }
        else if (s1 == 3) { x = 0x6E; y += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0); }
        else if (s1 == 7) { x = 0x10E; y = (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0) * 4 + 0x5A; }
        else if (s1 == 10) { x = 0x104; y = 0x5A; continue; }
        else if ((s1 == 12 || s1 == 13) && pp_ld_u32(PAK) == 0) continue;
        u32 tab = pp_ld_u32(G + 0x10);
        u32 ix = pp_ld_u16(pp_ld_u32(G + 0xC) + 0x38);
        u32 s7 = S16(x + 4);
        u32 s0 = pp_ld_u32(tab + 4u * ix + 4u * s1);
        if (s1 == 11 && pp_ld_s8(0x80146111u) != 0) s0 = pp_ld_u32(tab + 4u * ix + 0x38);
        u32 lx = CI(0x800B7170u, "ii", "sound_pitch_diff_calc", 2, A(s0), A(S16(x - 4)));
        u32 s6 = S16(y);
        CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(lx)), A(s6), A(s0));
        switch (s1) {
        case 0: time_call(fp, s2, pp_ld_f32(s3 + 0x40)); break;
        case 1: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8AE8u), A(pp_ld_u16(s3 + 0x44))); break;
        case 2: {
            u32 n = pp_ld_u16(s3 + 0x44);
            f32 f12 = 0.0f;
            if ((s32)n > 0) f12 = pp_ld_f32(s3 + 0x40) / u2f(n);
            time_call(fp, s2, f12);
            break;
        }
        case 3: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8AECu), A(pp_ld_u16(s3 + 0x46))); break;
        case 4: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8AF0u), A(pp_ld_u16(s3 + 0x48))); break;
        case 5: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8AF4u), A(pp_ld_u16(s3 + 0x4A))); break;
        case 6: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8AF8u), A(pp_ld_u16(s3 + 0x4C))); break;
        case 7: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8AFCu), A(pp_ld_u16(s3 + 0x4E))); break;
        case 8: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B00u), A(pp_ld_u16(s3 + 0x50))); break;
        case 9: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B04u), A(pp_ld_u16(s3 + 0x52))); break;
        case 10: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B08u), A(pp_ld_u16(s3 + 0x54))); break;
        case 11: CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(s2), A(0x803B8B0Cu), A(spd / 10u), A(spd % 10u)); break;
        case 12: {
            u32 r = CI(0x800B78A4u, "ii", "func_800B78A4", 2, A(pp_ld_u16(s3 + 0x5C) & 0xFFu), A(0x10));
            CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B18u), A(r));
            break;
        }
        case 13: {
            u32 r = CI(0x800B78A4u, "ii", "func_800B78A4", 2, A(pp_ld_u16(s3 + 0x5C) & 0xFF00u), A(0x10));
            CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B20u), A(r));
            break;
        }
        }
        if (s1 == 0 || s1 == 2) CI(0x800B42F0u, "i", "object_create", 1, A(2));
        CV(0x800B71D4u, "iii", "state_utility", 3, A(s7), A(s6), A(s2));
        if (s1 == 0 || s1 == 2) CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
        y += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    }
    pp_st_u32(fp + 0x84, x);
    pp_st_s32(fp + 0x80, y);
}

/* ---- 0x803AA3D8 ---------------------------------------------------------------------------- */
/* the two dialog boxes of 0x803AA3D8 (s8 0x803BA84D / 0x803BA854 == 1): text sprintf'd with the
 * string at G[4] + fmt (pak present) or G[4] + alt; mul = 2 / 0 extra rows for the first box */
static void list_box(u32 fp, s32 x, s32 *py, u32 fmt, u32 alt, u32 extra, int second)
{
    CV(0x800B65B4u, "f", "render_helper", 1, AF(0.0f));
    *py += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    u32 s1;
    if (pp_ld_u32(PAK) != 0) {
        CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(fp + 0x58), A(pp_ld_u32(pp_ld_u32(G + 4) + fmt)), A(0x803BA840u));
        s1 = fp + 0x58;
    } else s1 = pp_ld_u32(pp_ld_u32(G + 4) + alt);
    const u32 s2 = 0x803B8ACCu;
    s32 s0 = (s16)CI(0x800BDEBCu, "ii", "camera_zoom_fov", 2, A((u32)(s32)pp_ld_s16(s2 + 4)), A(s1));
    u32 lo = CI(0x800B3F50u, "", "object_bytes_sum_global", 0) * (u32)(s0 + (s32)extra);
    s32 v1 = pp_ld_s16(s2 + 4);
    s32 half = v1 / 2;
    u32 hb = lo + (u32)*py + 4;
    pp_st_u32(fp + 0x10, hb);
    CV(0x800B39BCu, "iiiii", "crowd_cheer_play", 5, A(pp_ld_u32(0x803B6530u)), A((u32)(x - half) - 4), A((u32)*py - 4),
       A((u32)(half + x) + 4), A(hb));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(1), A(3));
    pp_st_u32(fp + 0x10, 0xFFFFFFFFu);
    pp_st_u32(fp + 0x14, 0);
    pp_st_u32(fp + 0x18, s1);
    CV(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, A(S16(x)), A(S16(*py)), A((u32)(s32)pp_ld_s16(s2 + 4)),
       A((u32)(s32)pp_ld_s16(s2 + 6)), A(0xFFFFFFFFu), A(0), A(s1));
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    if (second) return;
    /* the first box: YES / NO under it */
    s0 = (s16)CI(0x800BDEBCu, "ii", "camera_zoom_fov", 2, A((u32)(s32)pp_ld_s16(s2 + 4)), A(s1));
    lo = CI(0x800B3F50u, "", "object_bytes_sum_global", 0) * (u32)(s0 + 1);
    *py += (s32)lo;
    s1 = label(0x30, 0);
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(pp_ld_s8(0x803BA850u) == 1 ? 0x16u : 1u));
    u32 lx = CI(0x800B7170u, "ii", "sound_pitch_diff_calc", 2, A(s1), A(S16(x - 5)));
    u32 y2 = S16(*py);
    CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(lx)), A(y2), A(s1));
    s1 = label(0x30, 1);
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(pp_ld_s8(0x803BA850u) == 0 ? 0x16u : 1u));
    CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(x + 5)), A(y2), A(s1));
}

/* rows 3..10: the (row - 3)-th note of the current player 0x803B65A4 in the pak lists */
static u32 list_note(u32 s0, u32 s1)
{
    u32 v0 = pp_ld_u32(PAK);
    u32 a1 = 0;
    if (v0 == 0) {
        v0 = pp_ld_u32(0x8012E6E0u);
        if (v0 == 0) return s1;
        s32 a3 = pp_ld_s8(0x803B65A4u);
        u32 v1 = pp_ld_u32(v0);
        for (;;) {
            u32 t9 = a1 + 3;
            u32 t7 = pp_ld_u8(pp_ld_u32(pp_ld_u32(v1 + 8)) + 0x10);
            if ((u32)a3 == t7) {
                if (s0 != t9) a1++;
                else { s1 = v1 + 0x14; a1++; }
            }
            v0 = pp_ld_u32(v1);
            if (v0 == 0) break;
            v1 = pp_ld_u32(v0);
        }
        return s1;
    }
    s32 a3 = pp_ld_s8(0x803B65A4u);
    s32 a2 = pp_ld_s32(0x803BA808u);
    u32 v1 = pp_ld_u32(v0);
    for (;;) {
        s32 d = (s32)s0 - a2;
        int lt = (s32)s0 < a2;
        u32 t7 = pp_ld_u8(pp_ld_u32(pp_ld_u32(v1 + 8)) + 0x10);
        if ((u32)a3 == t7) {
            u32 ad = (u32)(d < 0 ? -d : d);
            if (ad == a1) s1 = v1 + 0x14;
            a1++;
        }
        v0 = lt ? pp_ld_u32(v1 + 4) : pp_ld_u32(v1);
        if (v0 == 0) break;
        v1 = pp_ld_u32(v0);
    }
    return s1;
}

void fe_records_list(void)
{
    PP_FRAME_ROM(fp, 0xB0);
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(1));
    proj(fp, 0x803B6398u, fp + 0x54);
    f32 f4 = pp_ld_f32(0x803B63A0u);
    s32 x = pp_ld_s16(fp + 0x54);
    s32 y = pp_ld_s16(fp + 0x56);
    CV(0x800F6928u, "f", "func_800F6928", 1, AF(f4 - 10.0f));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    CI(0x800B42F0u, "i", "object_create", 1, A(0xD));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 s1 = pp_ld_u32(pp_ld_u32(G + 4) + 0xBC);
    u32 cx = CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s1), A(S16(x)));
    CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(cx)), A(S16(y)), A(s1));
    y += (s32)(CI(0x800B3F50u, "", "object_bytes_sum_global", 0) * 2u);
    CI(0x800B42F0u, "i", "object_create", 1, A(0xA));
    if (pp_ld_s8(0x803BA84Du) == 1) {
        list_box(fp, x, &y, 0x23C, 0x240, 2, 0);
        return;
    }
    if (pp_ld_s8(0x803BA854u) == 1) {
        list_box(fp, x, &y, 0x248, 0x24C, 0, 1);
        return;
    }
    const f32 f30 = 25.0f, f28 = 45.0f, f20 = 300.0f;
    const f32 f26 = pp_ld_f32(0x803B98ACu), f24 = pp_ld_f32(0x803B98B0u), f22 = pp_ld_f32(0x803B98B4u);
    (void)f20;
    u32 s6 = 0x803B5F28u;
    pp_st_u32(fp + 0x34, 0x803B5F58u);
    s32 s5 = 0, xv = x;
    for (u32 s0 = 0; s0 != 0xB; s0++, s6 += 0x40) {
        frame_box(fp, (u32)-0x14, 0, (u32)-0xA, 0xA);
        CV(0x800F6928u, "f", "func_800F6928", 1, AF(pp_ld_f32(s6 + 0x38) - 10.0f));
        proj(fp, pp_ld_u32(fp + 0x34), fp + 0x54);
        u32 kind = pp_ld_u32(s6);
        if (kind == 0xB) s5 = pp_ld_s16(fp + 0x54);
        else if (kind == 9) s5 = pg_scale(65.0f, pp_ld_s16(fp + 0x54));
        else s5 = pg_scale(f28, pp_ld_s16(fp + 0x54));
        y = pp_ld_s16(fp + 0x56);
        if (s0 == 1) {
            proj(fp, 0x803B62D8u, fp + 0x54);
            xv = pg_scale(f30, pp_ld_s16(fp + 0x54));
        } else {
            proj(fp, 0x803B6298u, fp + 0x54);
            xv = pg_scale(f28, pp_ld_s16(fp + 0x54));
        }
        if ((s32)s0 >= 3 && (s32)s0 < 0xB && s0 == pp_ld_u32(0x803BA808u)) {
            f32 f0 = pp_ld_f32(0x803B6270u);
            if (f0 < f22 || f24 < f0) {
                u32 v = pp_ld_u8(0x803B62A4u);
                if (v != 0) {
                    CV(0x800ED66Cu, "f", "func_800ED66C", 1, AF(u2f(v)));
                    if (pp_ld_f32(0x803B6270u) < f26) { shadow(fp); CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1)); }
                    else { shadow(fp); CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0x16)); }
                    s1 = label(0x64, 2);
                    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
                    CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(xv)), A(S16(y)), A(s1));
                    CI(0x800B42F0u, "i", "object_create", 1, A(0xA));
                }
            }
        }
        f32 f0 = pp_ld_f32(s6 + 8);
        if (f22 < f0 && f0 < f24) { pp_st_u32(fp + 0x34, pp_ld_u32(fp + 0x34) + 0x40); continue; }
        u32 v = pp_ld_u8(s6 + 0x3C);
        if (v == 0) { pp_st_u32(fp + 0x34, pp_ld_u32(fp + 0x34) + 0x40); continue; }
        CV(0x800ED66Cu, "f", "func_800ED66C", 1, AF(u2f(v)));
        if (pp_ld_f32(s6 + 8) < f26) { shadow(fp); CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1)); }
        else { shadow(fp); CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0x16)); }
        if (s0 == 0) {
            s1 = label(0x64, 0);
            CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(s5)), A(S16(y)), A(s1));
        } else if (s0 == 1) {
            u32 y2 = S16(y);
            CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(s5)), A(y2), A(label(0x64, 1)));
            s1 = pp_ld_u32(0x8011EAD0u + 4u * (u32)pp_ld_s8(0x803B65A4u));
            CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(xv)), A(y2), A(s1));
        } else if (s0 == 2) {
            u32 sel = pp_ld_u32(0x803BA830u + 4u * (u32)pp_ld_s8(0x803B65A4u)) + 4u;
            u32 y2 = S16(y);
            if (sel < 5) {
                static const u16 off[5] = { 0x294, 0x2A4, 0x298, 0x2A0, 0x250 };
                s1 = pp_ld_u32(pp_ld_u32(G + 4) + off[sel]);
            }
            CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0));
            u32 cx2 = CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s1), A(S16(s5)));
            CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(cx2)), A(y2), A(s1));
        } else if ((s32)s0 >= 3 && (s32)s0 < 0xB) {
            u32 y2 = S16(y);
            s1 = list_note(s0, s1);
            u32 w = CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s1), A(0xFFFFFFFFu));
            if (!(w < 0x8D)) CV(0x800ED764u, "i", "mode_byte_set", 1, A(0));
            CV(0x800BE9A0u, "iiii", "music_fade", 4, A(S16(s5)), A(y2), A(0x62), A(s1));
            CV(0x800ED764u, "i", "mode_byte_set", 1, A(0xFFFFFFFFu));
        }
        CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
        pp_st_u32(fp + 0x34, pp_ld_u32(fp + 0x34) + 0x40);
    }
}

/* ---- 0x803AD57C ---------------------------------------------------------------------------- */
static void page6(u32 fp)
{
    u32 s3 = rec_block();
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 buf = fp + 0x90;
    s32 x = pp_ld_s32(fp + 0xC0), y = pp_ld_s32(fp + 0xBC);
    for (u32 s0 = 0; s0 != 0x28; s0 += 4, s3 += 4) {
        if (s0 == 0) { x = 0x6E; y = 0x5A; }
        else if (s0 == 0x14) { x = 0xFA; y = 0x5A; }
        u32 a2 = pp_ld_u32(pp_ld_u32(G + 0x10) + 4u * pp_ld_u16(pp_ld_u32(G + 0xC) + 0x4A) + s0);
        u32 xl = S16(x - 4), xr = S16(x + 4);
        pp_st_u32(fp + 0x7C, xr);
        pp_st_u32(fp + 0x84, xl);
        CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(buf), A(0x803B8B60u), A(a2));
        u32 lx = CI(0x800B7170u, "ii", "sound_pitch_diff_calc", 2, A(buf), A((u32)(s32)pp_ld_s16(fp + 0x86)));
        u32 yy = S16(y);
        pp_st_u32(fp + 0x84, yy);
        CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(lx)), A(yy), A(buf));
        CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(buf), A(0x803B8B64u), A(pp_ld_u32(s3 + 0x14)));
        CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)pp_ld_s16(fp + 0x7E)), A((u32)(s32)pp_ld_s16(fp + 0x86)), A(buf));
        y += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    }
    pp_st_s32(fp + 0xC0, x);
    pp_st_s32(fp + 0xBC, y);
    u32 h = CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    frame_box(fp, 0x14, 0x56, 0x12C, h * 5u + 0x5Eu);
}

s32 fe_records_page(u32 a0)
{
    PP_FRAME_ROM(fp, 0x138);
    pp_st_u32(fp + 0x138, a0);
    CV(0x800B65B4u, "f", "render_helper", 1, AF(0.0f));
    u32 mode = pp_ld_u32(0x803BA804u);
    if (mode == 0) {
        CV(0x803AA3D8u, "", "fe_records_list", 0);
        CV(0x800B65B4u, "f", "render_helper", 1, AF(-1.0f));
        return 1;
    }
    if (mode != 1) {
        CV(0x800B65B4u, "f", "render_helper", 1, AF(-1.0f));
        return 1;
    }
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(1), A(1));
    proj(fp, 0x803B6398u, fp + 0xD8);
    f32 f4 = pp_ld_f32(0x803B63A0u);
    s32 x = pp_ld_s16(fp + 0xD8), y = pp_ld_s16(fp + 0xDA);
    CV(0x800F6928u, "f", "func_800F6928", 1, AF(f4 - 10.0f));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    CI(0x800B42F0u, "i", "object_create", 1, A(0xD));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 p = pp_ld_u32(PAK), a3;
    if (p != 0) a3 = pp_ld_u32(p) + 0x14;
    else a3 = pp_ld_u32(pp_ld_u32(G + 4) + 0x2C0);
    CV(0x800BE9A0u, "iiii", "music_fade", 4, A(S16(x)), A(S16(y)), A(0x8C), A(a3));
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(1));
    CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    u32 s2 = 0x803B5F28u, s7 = fp + 0xDC;
    for (u32 s4 = 0; s4 != 2; s4++, s2 += 0x40) {
        f32 f0 = pp_ld_f32(s2 + 0x2C8);
        if (pp_ld_f32(0x803B9980u) < f0 && f0 < pp_ld_f32(0x803B9984u)) continue;
        u32 v = pp_ld_u8(s2 + 0x2FC);
        if (v == 0) continue;
        u32 s0 = s2 + 0x2F0;
        pp_st_u32(fp + 0x7C, s4 * 4);
        CV(0x800ED66Cu, "f", "func_800ED66C", 1, AF(u2f(v)));
        if (pp_ld_f32(s2 + 0x2C8) < pp_ld_f32(0x803B9988u)) { shadow(fp); CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1)); }
        else { shadow(fp); CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0x16)); }
        CV(0x800F6928u, "f", "func_800F6928", 1, AF(pp_ld_f32(s2 + 0x2F8) - 10.0f));
        proj(fp, s0, fp + 0xD8);
        s32 lx = pg_scale(35.0f, pp_ld_s16(fp + 0xD8));
        s32 s3 = pp_ld_s16(fp + 0xDA);
        proj(fp, 0x803B6318u, fp + 0xD8);
        s32 vx = pg_scale(55.0f, pp_ld_s16(fp + 0xD8));
        u32 lab = pp_ld_u32(pp_ld_u32(G + 0x10) + 4u * pp_ld_u16(pp_ld_u32(G + 0xC) + 0x66) + pp_ld_u32(fp + 0x7C));
        u32 s1 = S16(s3);
        CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(lx)), A(s1), A(lab));
        if (s4 == 0) {
            u32 stat = pp_ld_u32(0x803BA880u), str;
            if (stat == 4) {
                u32 nm = pp_ld_u32(pp_ld_u32(G + 0x10) + 4u * pp_ld_u16(pp_ld_u32(G + 0xC) + 0x58) + 4u * (u32)pp_ld_s8(0x803BA860u));
                CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(s7), A(0x803B8AD8u), A(nm), A(pp_ld_u32(pp_ld_u32(G + 4) + 0xA8)));
                str = s7;
            } else if (stat == 5) {
                str = pp_ld_u32(pp_ld_u32(G + 4) + 0x2C0);
            } else {
                s32 tv = pp_ld_s8(0x803BA858u);
                s32 t = tv < 13 ? tv / 2 : tv - 6;
                if (tv < 12 && (tv & 1)) {
                    u32 nm = pp_ld_u32(0x8011A8D8u + 4u * (u32)t);
                    CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(s7), A(0x803B8AE0u), A(nm), A(pp_ld_u32(pp_ld_u32(G + 4) + 0x18)));
                    str = s7;
                } else {
                    str = pp_ld_u32(0x8011A8D8u + 4u * (u32)t);
                }
            }
            CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(vx)), A(s1), A(str));
        } else if (s4 == 1) {
            u32 pg = pp_ld_u32(0x803BA818u + 4u * pp_ld_u32(0x803BA880u));
            u32 str = pp_ld_u32(pp_ld_u32(G + 0x10) + 4u * pg + 4u * pp_ld_u16(pp_ld_u32(G + 0xC) + 0x68));
            CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(vx)), A(s1), A(str));
        }
    }
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    CV(0x800ED66Cu, "f", "func_800ED66C", 1, AF(-1.0f));
    CV(0x800B65B4u, "f", "render_helper", 1, AF(0.0f));
    u32 pg = pp_ld_u32(0x803BA818u + 4u * pp_ld_u32(0x803BA880u));
    switch (pg) {
    case 0: CV(0x803AD0D4u, "", "fe_records_totals", 0); break;
    case 1: CV(0x803ACF5Cu, "i", "fe_records_laps", 1, A(0)); break;
    case 2: CV(0x803ACF5Cu, "i", "fe_records_laps", 1, A(1)); break;
    case 3: CV(0x803ACF5Cu, "i", "fe_records_laps", 1, A(2)); break;
    case 4: CV(0x803ACD5Cu, "", "fe_records_counts", 0); break;
    case 5: CV(0x803ACA94u, "", "fe_records_stats", 0); break;
    case 6: page6(fp); break;
    case 7: CV(0x803AC7F4u, "", "ovl1_func_803AC7F4", 0); break;
    case 8: CV(0x803AC54Cu, "", "ovl1_func_803AC54C", 0); break;
    case 9: CV(0x803ABEC8u, "", "ovl1_func_803ABEC8", 0); break;
    case 10: CV(0x803AB848u, "", "ovl1_func_803AB848", 0); break;
    case 11: CV(0x803AB5FCu, "", "ovl1_func_803AB5FC", 0); break;
    case 12: CV(0x803AAF0Cu, "", "ovl1_func_803AAF0C", 0); break;
    default: break;
    }
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    CV(0x800B65B4u, "f", "render_helper", 1, AF(-1.0f));
    return 1;
}

/* ==== batch 15 final lane F (docs/116): the RECORDS / TOTALS pages 7, 8 and 11 of fe_records_page ============ */
/* the width of a string (0x800B3FA4 (s, -1)) */
static u32 str_w(u32 s) { return CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s), A(0xFFFFFFFFu)); }

/* ---- 0x803AC7F4 (frame 0x68): page 7, four rows of the 24-byte record of the TRACK row value v (s8 0x803BA858): pak
 * ? **(*pak + 0x2C) + 24 v + 0x42C : 24 v - 0x240 + 0x801515F8. Font 11, colour 1; row k (y from 0x5A, x 0xBE; the
 * x / y the ROM keeps in s7 / s5 start as its frame words sp+0x60 / sp+0x5C and are written back there): the label
 * LABEL(0x3E, k) right-aligned (0x800B7170 (label, x - 4)) at y, the value at x + 4: rows 0 / 1 the times f32 +4 / +8
 * (0x803AC330, font 2), rows 2 / 3 "%..." (0x803B8B68 / 0x803B8B6C) of u16 +0xC / +0xE; y += line height. The jump
 * table 0x803B990C has seven arms; the row counter only reaches 0..3 (arms 4..6 never run, not ported). Then the frame
 * 0x800B39BC (*0x803B6530, 0x28, 0x56, 0x118, 4 h + 0x5E). */
void fe_records_p7(void)
{
    PP_FRAME_ROM(fp, 0x68);
    u32 p = pp_ld_u32(PAK), s3;
    s32 v = pp_ld_s8(0x803BA858u);
    if (p != 0) s3 = pp_ld_u32(pp_ld_u32(pp_ld_u32(p) + 0x2C)) + (u32)v * 24u + 0x42Cu;
    else s3 = ((u32)v * 24u - 0x240u) + 0x801515F8u;
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 x = pp_ld_u32(fp + 0x60);
    s32 y = pp_ld_s32(fp + 0x5C);
    const u32 s2 = fp + 0x2C;
    for (u32 s1 = 0; s1 != 4; s1++) {
        if (s1 == 0) { x = 0xBE; y = 0x5A; }
        u32 s0 = label(0x3E, s1);
        u32 s6 = S16(x + 4);
        u32 lx = CI(0x800B7170u, "ii", "sound_pitch_diff_calc", 2, A(s0), A(S16(x - 4)));
        u32 s4 = S16(y);
        CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(lx)), A(s4), A(s0));
        switch (s1) {   /* jump table 0x803B990C */
        case 0: time_call(fp, s2, pp_ld_f32(s3 + 4)); break;
        case 1: time_call(fp, s2, pp_ld_f32(s3 + 8)); break;
        case 2: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B68u), A(pp_ld_u16(s3 + 0xC))); break;
        default: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s2), A(0x803B8B6Cu), A(pp_ld_u16(s3 + 0xE))); break;
        }
        if (s1 == 0 || s1 == 1) CI(0x800B42F0u, "i", "object_create", 1, A(2));
        CV(0x800B71D4u, "iii", "state_utility", 3, A(s6), A(s4), A(s2));
        if (s1 == 0 || s1 == 1) CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
        y += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    }
    pp_st_u32(fp + 0x60, x);
    pp_st_u32(fp + 0x5C, (u32)y);
    u32 h = CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    frame_box(fp, 0x28, 0x56, 0x118, h * 4u + 0x5Eu);
}

/* ---- 0x803AC54C (frame 0x70): page 8, eight rows of the 28-byte record of the row value s8 0x803BA860 (v): pak ?
 * **(*pak + 0x2C) + 28 v + 0x684 : 28 v + 0x80151618. As page 7 with x 0xB4 (frame words sp+0x68 / sp+0x64; only x is
 * written back): rows 0..6 "%..." (0x803B8B7C + 4 k) of u16 +4 + 2 k, row 7 the time f32 +0x14 (0x803AC330, font 2).
 * The jump table 0x803B98E8 has nine arms (arm 8, "%..." of the word +0x18, never runs: not ported). Frame (0x32,
 * 0x56, 0x10E, y + 4). */
void fe_records_p8(void)
{
    PP_FRAME_ROM(fp, 0x70);
    u32 p = pp_ld_u32(PAK), s2;
    s32 v = pp_ld_s8(0x803BA860u);
    if (p != 0) s2 = pp_ld_u32(pp_ld_u32(pp_ld_u32(p) + 0x2C)) + (u32)v * 28u + 0x684u;
    else s2 = (u32)v * 28u + 0x80151618u;
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 x = pp_ld_u32(fp + 0x68);
    s32 y = pp_ld_s32(fp + 0x64);
    const u32 s1 = fp + 0x34;
    for (u32 s3 = 0; s3 != 8; s3++) {
        if (s3 == 0) { x = 0xB4; y = 0x5A; }
        u32 s0 = label(0x40, s3);
        u32 s7 = S16(x + 4);
        u32 lx = CI(0x800B7170u, "ii", "sound_pitch_diff_calc", 2, A(s0), A(S16(x - 4)));
        u32 s4 = S16(y);
        CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(lx)), A(s4), A(s0));
        if (s3 < 7)     /* jump table 0x803B98E8 arms 0..6 */
            CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s1), A(0x803B8B7Cu + 4u * s3), A(pp_ld_u16(s2 + 4u + 2u * s3)));
        else
            time_call(fp, s1, pp_ld_f32(s2 + 0x14));
        if (s3 == 7) CI(0x800B42F0u, "i", "object_create", 1, A(2));
        CV(0x800B71D4u, "iii", "state_utility", 3, A(s7), A(s4), A(s1));
        if (s3 == 7) CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
        y += (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    }
    pp_st_u32(fp + 0x68, x);
    frame_box(fp, 0x32, 0x56, 0x10E, (u32)y + 4);
}

/* ---- 0x803AB5FC (frame 0x20): page 11, the unlocked extras (only with a pak record set, *0x803BA800 != 0).
 * 0x800B669C (0, 3); unl_recompute 0x800F2A28 () run with one player and player 1's profile = the pak's record (the
 * player count s16 0x8014A108 and the profile word 0x8014A160 restored after); font 12, colour 1; for the extras k =
 * 6..12 with s8 0x80150E30 [k] set: the name *(0x80110D70 + 4 k) centred at x 0xA0 (0x800B71A0) at y (s16, from
 * 0x5A), y += line height; w = the widest name (start 0x14; a name not narrower, compared unsigned, replaces it,
 * s16). Nothing unlocked: the text *(G[4] + 0xF4) the same way. Frame (0x98 - w / 2, 0x56, w / 2 + 0xA8, y + 4). The
 * loop's tests of k against 0..5 (0x803AB688..0x803AB6B0) never hold (k starts at 6). */
static s32 p11_line(u32 s, s32 w, s32 *y)
{
    if (str_w(s) < (u32)w) w = (s16)w;
    else w = (s16)str_w(s);
    u32 x = CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s), A(0xA0));
    CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(x)), A(S16(*y)), A(s));
    *y = (s16)(*y + (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0));
    return w;
}
void fe_records_p11(void)
{
    PP_FRAME_ROM(fp, 0x20);
    if (pp_ld_u32(PAK) == 0) return;
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    {
        u32 s0 = pp_ld_u32(0x8014A160u);
        s32 s1 = pp_ld_s16(0x8014A108u);
        pp_st_u16(0x8014A108u, 1);
        pp_st_u32(0x8014A160u, pp_ld_u32(PAK));
        CV(0x800F2A28u, "", "net_state_validate", 0);
        pp_st_u32(0x8014A160u, s0);
        pp_st_u16(0x8014A108u, (u16)s1);
    }
    CI(0x800B42F0u, "i", "object_create", 1, A(0xC));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    s32 w = 0x14, y = 0x5A;
    for (s32 k = 6; k < 0xD; k++) {
        if (pp_ld_s8(0x80150E30u + (u32)k) == 0) continue;
        w = p11_line(pp_ld_u32(0x80110D70u + 4u * (u32)k), w, &y);
    }
    if (y == 0x5A) w = p11_line(pp_ld_u32(pp_ld_u32(G + 4) + 0xF4), w, &y);
    s32 h = w / 2;
    pp_st_u32(fp + 0x10, (u32)(y + 4));
    CV(0x800B39BCu, "iiiii", "crowd_cheer_play", 5, A(pp_ld_u32(0x803B6530u)), A((u32)(0x98 - h)), A(0x56), A((u32)(h + 0xA8)),
       A((u32)(y + 4)));
}

/* ---- 0x803ABEC8 (frame 0x98): page 9, the pak record set's grand totals (only with a pak, *0x803BA800 != 0; the
 * five s16 sums sp+0x7E..0x86 and the word sp+0x88 are zeroed first). R = **(**pak + 0x2C): the twelve 0x60-byte
 * track records R + 0x60 t: s5 += word +0xE4; for t < 6 the bit counts 0x800B78A4 (u16 +0xE8 & 0xFF / & 0xFF00, 16)
 * summed into sp+0x84 / sp+0x82; the four 0x40-byte blocks R + 0x40 b: sp+0x88 += word +0x518, the bit counts of u16
 * +0x548 into sp+0x80 / sp+0x7E; the eight 12-byte entries: sp+0x86 += u16 +0x614 + 12 e. Font 11, colour 1; seven rows
 * k (x 0xB4, y from 0x5A; the ROM's s7 / s4 start as its frame halfwords sp+0x92 / sp+0x90 and are written back):
 * LABEL(0x42, k) (row 0 with km/h, s8 0x80146111: LABEL(0x38, 7)) right-aligned at x - 4, the value at x + 4: row 0
 * the distance s5 as "%d.%d" (0x803B8B9C, km/h: s5 x 10 / 6 first; else 0x803B8BA8) / 10 and % 10 (u32), row 1 the word
 * sum (0x803B8BB4), row 2 sp+0x86 (0x803B8BB8), rows 3..6 sp+0x84 / 82 / 80 / 7E with 0x30 / 0x30 / 0x20 / 0x20
 * (0x803B8BBC / C4 / CC / D4); y += line height (s16). Frame (0xC, 0x56, 0x134, 7 h + 0x5E). */
static u32 bits16(u32 v) { return CI(0x800B78A4u, "ii", "func_800B78A4", 2, A(v), A(0x10)); }
void fe_records_p9(void)
{
    PP_FRAME_ROM(fp, 0x98);
    u32 s5 = 0;
    pp_st_u32(fp + 0x88, 0);
    pp_st_u16(fp + 0x86, 0);
    pp_st_u16(fp + 0x84, 0);
    pp_st_u16(fp + 0x82, 0);
    pp_st_u16(fp + 0x80, 0);
    pp_st_u16(fp + 0x7E, 0);
    if (pp_ld_u32(PAK) == 0) return;
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    for (s32 t = 0; t < 0xC; t++) {
        u32 s1 = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(PAK)) + 0x2C)) + (u32)t * 0x60u;
        s5 += pp_ld_u32(s1 + 0xE4);
        s1 += 0x8C;
        if (t < 6) {
            pp_st_u16(fp + 0x84, (u16)(pp_ld_u16(fp + 0x84) + bits16(pp_ld_u16(s1 + 0x5C) & 0xFFu)));
            pp_st_u16(fp + 0x82, (u16)(pp_ld_u16(fp + 0x82) + bits16(pp_ld_u16(s1 + 0x5C) & 0xFF00u)));
        }
    }
    for (s32 b = 0; b < 4; b++) {
        u32 s1 = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(PAK)) + 0x2C)) + ((u32)b << 6);
        pp_st_u32(fp + 0x88, pp_ld_u32(fp + 0x88) + pp_ld_u32(s1 + 0x518));
        s1 += 0x50C;
        pp_st_u16(fp + 0x80, (u16)(pp_ld_u16(fp + 0x80) + bits16(pp_ld_u16(s1 + 0x3C) & 0xFFu)));
        pp_st_u16(fp + 0x7E, (u16)(pp_ld_u16(fp + 0x7E) + bits16(pp_ld_u16(s1 + 0x3C) & 0xFF00u)));
    }
    {
        u32 a0 = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(PAK)) + 0x2C));
        u32 a1 = pp_ld_u16(fp + 0x86);
        for (u32 e = 0; e < 8; e++) a1 = (a1 + pp_ld_u16(a0 + e * 12u + 0x614)) & 0xFFFFu;
        pp_st_u16(fp + 0x86, (u16)a1);
    }
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    s32 x = pp_ld_s16(fp + 0x92), y = pp_ld_s16(fp + 0x90);
    const u32 s1 = fp + 0x48;
    for (s32 k = 0; k < 7; k++) {
        if (k == 0) { x = 0xB4; y = 0x5A; }
        u32 s0 = label(0x42, (u32)k);
        u32 a1 = S16(x - 4);
        u32 s6 = S16(x + 4);
        if (k == 0 && pp_ld_s8(0x80146111u) != 0) s0 = label(0x38, 7);
        u32 lx = CI(0x800B7170u, "ii", "sound_pitch_diff_calc", 2, A(s0), A(a1));
        CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(lx)), A(S16(y)), A(s0));
        switch (k) {   /* jump table 0x803B98CC */
        case 0:
            if (pp_ld_s8(0x80146111u) != 0) {
                u32 v = (s5 * 10u) / 6u;
                CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(s1), A(0x803B8B9Cu), A(v / 10u), A(v % 10u));
            } else {
                CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(s1), A(0x803B8BA8u), A(s5 / 10u), A(s5 % 10u));
            }
            break;
        case 1: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s1), A(0x803B8BB4u), A(pp_ld_u32(fp + 0x88))); break;
        case 2: CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(s1), A(0x803B8BB8u), A(pp_ld_u16(fp + 0x86))); break;
        case 3: CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(s1), A(0x803B8BBCu), A(pp_ld_u16(fp + 0x84)), A(0x30)); break;
        case 4: CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(s1), A(0x803B8BC4u), A(pp_ld_u16(fp + 0x82)), A(0x30)); break;
        case 5: CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(s1), A(0x803B8BCCu), A(pp_ld_u16(fp + 0x80)), A(0x20)); break;
        default: CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(s1), A(0x803B8BD4u), A(pp_ld_u16(fp + 0x7E)), A(0x20)); break;
        }
        CV(0x800B71D4u, "iii", "state_utility", 3, A(s6), A(S16(y)), A(s1));
        y = (s16)(y + (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0));
    }
    pp_st_u16(fp + 0x92, (u16)x);
    pp_st_u16(fp + 0x90, (u16)y);
    u32 h = CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    frame_box(fp, 0xC, 0x56, 0x134, h * 7u + 0x5Eu);
}

/* one centred list line at x (s16): the widest-line tracking of pages 10 / 11 (a line not narrower than w, compared
 * unsigned, replaces it; s16), 0x800B71A0 (s, x), the text at y, y += line height (s16) */
static s32 wline(u32 s, s32 x, s32 w, s32 *y)
{
    if (str_w(s) < (u32)w) w = (s16)w;
    else w = (s16)str_w(s);
    u32 cx = CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s), A(S16(x)));
    CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(cx)), A(S16(*y)), A(s));
    *y = (s16)(*y + (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0));
    return w;
}

/* ---- 0x803AB848 (frame 0x70): page 10, the unlocked tracks and cars (only with a pak). unl_recompute 0x800F2A28 as
 * on page 11. Unlock bytes s8 0x80150DD8 [k], k 0..18 (k 0..3, 6..9, 14 never listed): a = some k < 14 set, b = some k
 * > 14 set or s8 0x80150E88 [1..3] set. Font 12, colour 1; x = a && b ? 0x50 : 0xA0, y = 0x5A, the lowest y m (s16
 * sp+0x5E) = 0x5A; the tracks k (names *(0x8011A8D8 + 4 k)) as wline at x; at k == 14 (the second column) x = a && b ?
 * 0xF0 : 0xA0 and, with both, y = 0x5A again; after every k past the first four, m = max (m, y); then for c 1..3 with
 * s8 0x80150E88 [c] set the text sprintf ("%s%s" 0x803B8BDC, LABEL(0x58, c), *(G[4] + 0xA8)) as wline at x. Nothing at
 * all: the four texts *(G[4] + 0xE4 / E8 / EC / F0) as wline at 0xA0; both: w += 0xA0. m = max (m, y); frame (0x98 -
 * w / 2, 0x56, w / 2 + 0xA8, m + 4). The ROM keeps w in s6 (start 0x14). */
void fe_records_p10(void)
{
    PP_FRAME_ROM(fp, 0x70);
    if (pp_ld_u32(PAK) == 0) return;
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    {
        u32 s1 = pp_ld_u32(0x8014A160u);
        s32 s2 = pp_ld_s16(0x8014A108u);
        pp_st_u16(0x8014A108u, 1);
        pp_st_u32(0x8014A160u, pp_ld_u32(PAK));
        CV(0x800F2A28u, "", "net_state_validate", 0);
        pp_st_u32(0x8014A160u, s1);
        pp_st_u16(0x8014A108u, (u16)s2);
    }
    int a = 0, b = 0;
    for (s32 k = 0; k < 0x13; k++) {
        if (k <= 3 || k == 0xE || (k >= 6 && k <= 9)) continue;
        if (pp_ld_s8(0x80150DD8u + (u32)k) == 0) continue;
        if (k < 0xE) a = 1; else b = 1;
    }
    for (s32 c = 1; c < 4; c++)
        if (pp_ld_s8(0x80150E88u + (u32)c) != 0) b = 1;
    CI(0x800B42F0u, "i", "object_create", 1, A(0xC));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    s32 y = 0x5A, w = 0x14;
    s32 x = a ? (b ? 0x50 : 0xA0) : 0xA0;
    pp_st_u16(fp + 0x5E, 0x5A);
    for (s32 k = 0; k < 0x13; k++) {
        if (k == 0xE) {
            x = a && b ? 0xF0 : 0xA0;
            if (a && b) y = 0x5A;
        }
        if (k <= 3 || k == 0xE || (k >= 6 && k <= 9)) continue;
        if (pp_ld_s8(0x80150DD8u + (u32)k) != 0) w = wline(pp_ld_u32(0x8011A8D8u + 4u * (u32)k), x, w, &y);
        if (!(y < pp_ld_s16(fp + 0x5E))) pp_st_u16(fp + 0x5E, (u16)y);
    }
    const u32 s1 = fp + 0x2C;
    for (s32 c = 1; c < 4; c++) {
        if (pp_ld_s8(0x80150E88u + (u32)c) == 0) continue;
        CV(0x800B4360u, "iiii", "fcvt_wrapper", 4, A(s1), A(0x803B8BDCu), A(label(0x58, (u32)c)), A(pp_ld_u32(pp_ld_u32(G + 4) + 0xA8)));
        w = wline(s1, x, w, &y);
    }
    if (!a && !b) {
        for (u32 o = 0xE4; o <= 0xF0; o += 4) w = wline(pp_ld_u32(pp_ld_u32(G + 4) + o), 0xA0, w, &y);
    } else if (a && b) {
        w = (s16)(w + 0xA0);
    }
    if (!(y < pp_ld_s16(fp + 0x5E))) pp_st_u16(fp + 0x5E, (u16)y);
    s32 m = pp_ld_s16(fp + 0x5E);
    s32 h = w / 2;
    pp_st_u32(fp + 0x10, (u32)(m + 4));
    CV(0x800B39BCu, "iiiii", "crowd_cheer_play", 5, A(pp_ld_u32(0x803B6530u)), A((u32)(0x98 - h)), A(0x56), A((u32)(h + 0xA8)),
       A((u32)(m + 4)));
}

/* ---- 0x803AAF0C (frame 0x20): page 12, the unlocked extras in four lists (only with a pak; unl_recompute 0x800F2A28
 * as on page 11). Colour 1. Each list: font 11, its heading LABEL(0x44, n) centred (0x800B71A0) at x, then font 12 and
 * one centred line LABEL(off, k) per set unlock byte; none set: LABEL(0x1E, 0) (and the "something listed" flag s7,
 * initially 1, stays; any listed clears it). List 0: x 0x50, y 0x5A, bytes 0x80150ED8 [3..8], LABEL(0xC, k); a line
 * height gap; list 1: x 0x50, 0x80150F40 [3..5], LABEL(0x10, k); the left column's bottom s6 = y + 4 (s16). List 2: x
 * 0xF0, y 0x5A again, 0x80150EB8 [2..7], LABEL(8, k); a gap; list 3: x 0xF0, 0x80150F00 [1..4], LABEL(0xE, k). Nothing
 * listed at all: a gap and *(G[4] + 0xF8) centred at 0xA0. The frame (0xC, 0x56, 0x134, max (s6, y + 4)). */
static void cline(u32 s, s32 x, s32 *y)
{
    u32 cx = CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s), A(S16(x)));
    CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(cx)), A(S16(*y)), A(s));
    *y = (s16)(*y + (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0));
}
static s32 line_h(void) { return (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0); }
/* one list of page 12: the set bytes of tab [lo..hi) as LABEL(off, k) at x; returns 1 when none was set (the "none"
 * line printed) */
static int p12_list(u32 tab, s32 lo, s32 hi, u32 off, s32 x, s32 *y)
{
    int none = 1;
    for (s32 k = lo; k < hi; k++) {
        if (pp_ld_s8(tab + (u32)k) == 0) continue;
        none = 0;
        cline(label(off, (u32)k), x, y);
    }
    if (none) cline(label(0x1E, 0), x, y);
    return none;
}
void fe_records_p12(void)
{
    PP_FRAME_ROM(fp, 0x20);
    if (pp_ld_u32(PAK) == 0) return;
    int s7 = 1;
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    {
        u32 s0 = pp_ld_u32(0x8014A160u);
        s32 s1 = pp_ld_s16(0x8014A108u);
        pp_st_u16(0x8014A108u, 1);
        pp_st_u32(0x8014A160u, pp_ld_u32(PAK));
        CV(0x800F2A28u, "", "net_state_validate", 0);
        pp_st_u32(0x8014A160u, s0);
        pp_st_u16(0x8014A108u, (u16)s1);
    }
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    s32 y = 0x5A;
    {
        u32 s1 = label(0x44, 0);
        u32 cx = CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s1), A(0x50));
        CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(cx)), A(0x5A), A(s1));
        y = (s16)(line_h() + 0x5A);
    }
    CI(0x800B42F0u, "i", "object_create", 1, A(0xC));
    if (!p12_list(0x80150ED8u, 3, 9, 0xC, 0x50, &y)) s7 = 0;
    y = (s16)(y + line_h());
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    cline(label(0x44, 1), 0x50, &y);
    CI(0x800B42F0u, "i", "object_create", 1, A(0xC));
    if (!p12_list(0x80150F40u, 3, 6, 0x10, 0x50, &y)) s7 = 0;
    s32 s6 = (s16)(y + 4);
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    {
        u32 s1 = label(0x44, 2);
        u32 cx = CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s1), A(0xF0));
        CV(0x800B71D4u, "iii", "state_utility", 3, A(S16(cx)), A(0x5A), A(s1));
        y = (s16)(line_h() + 0x5A);
    }
    CI(0x800B42F0u, "i", "object_create", 1, A(0xC));
    if (!p12_list(0x80150EB8u, 2, 8, 0x8, 0xF0, &y)) s7 = 0;
    y = (s16)(y + line_h());
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    cline(label(0x44, 3), 0xF0, &y);
    CI(0x800B42F0u, "i", "object_create", 1, A(0xC));
    if (!p12_list(0x80150F00u, 1, 5, 0xE, 0xF0, &y)) s7 = 0;
    if (s7 != 0) {
        y = (s16)(y + line_h());
        cline(pp_ld_u32(pp_ld_u32(G + 4) + 0xF8), 0xA0, &y);
    }
    s32 v = y + 4;
    if (!(v < s6)) s6 = (s16)v;
    frame_box(fp, 0xC, 0x56, 0x134, (u32)s6);
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_page(const PPArg *a) { RET0; r.i = (u32)fe_records_page(a[0].v.i); return r; }
static PPRet t_list(const PPArg *a) { RET0; (void)a; fe_records_list(); return r; }
static PPRet t_time(const PPArg *a) { RET0; fe_records_time(a[0].v.i, a[1].v.f); return r; }
static PPRet t_laps(const PPArg *a) { RET0; fe_records_laps(a[0].v.i); return r; }
static PPRet t_counts(const PPArg *a) { RET0; (void)a; fe_records_counts(); return r; }
static PPRet t_stats(const PPArg *a) { RET0; (void)a; fe_records_stats(); return r; }
static PPRet t_totals(const PPArg *a) { RET0; (void)a; fe_records_totals(); return r; }
static PPRet t_p7(const PPArg *a) { RET0; (void)a; fe_records_p7(); return r; }
static PPRet t_p8(const PPArg *a) { RET0; (void)a; fe_records_p8(); return r; }
static PPRet t_p11(const PPArg *a) { RET0; (void)a; fe_records_p11(); return r; }
static PPRet t_p9(const PPArg *a) { RET0; (void)a; fe_records_p9(); return r; }
static PPRet t_p10(const PPArg *a) { RET0; (void)a; fe_records_p10(); return r; }
static PPRet t_p12(const PPArg *a) { RET0; (void)a; fe_records_p12(); return r; }
static const PPPortInfo pg_803AD57C = { "fe_records_page", 0x803AD57Cu, "i", 'i', 32, t_page, 'A' };
static const PPPortInfo pg_803AA3D8 = { "fe_records_list", 0x803AA3D8u, "", 'v', 32, t_list, 'A' };
static const PPPortInfo pg_803AC330 = { "fe_records_time", 0x803AC330u, "if", 'v', 32, t_time, 'A' };
static const PPPortInfo pg_803ACF5C = { "fe_records_laps", 0x803ACF5Cu, "i", 'v', 32, t_laps, 'A' };
static const PPPortInfo pg_803ACD5C = { "fe_records_counts", 0x803ACD5Cu, "", 'v', 32, t_counts, 'A' };
static const PPPortInfo pg_803ACA94 = { "fe_records_stats", 0x803ACA94u, "", 'v', 32, t_stats, 'A' };
static const PPPortInfo pg_803AD0D4 = { "fe_records_totals", 0x803AD0D4u, "", 'v', 32, t_totals, 'A' };
static const PPPortInfo pg_803AC7F4 = { "fe_records_p7", 0x803AC7F4u, "", 'v', 32, t_p7, 'A' };
static const PPPortInfo pg_803AC54C = { "fe_records_p8", 0x803AC54Cu, "", 'v', 32, t_p8, 'A' };
static const PPPortInfo pg_803AB5FC = { "fe_records_p11", 0x803AB5FCu, "", 'v', 32, t_p11, 'A' };
static const PPPortInfo pg_803ABEC8 = { "fe_records_p9", 0x803ABEC8u, "", 'v', 32, t_p9, 'A' };
static const PPPortInfo pg_803AB848 = { "fe_records_p10", 0x803AB848u, "", 'v', 32, t_p10, 'A' };
static const PPPortInfo pg_803AAF0C = { "fe_records_p12", 0x803AAF0Cu, "", 'v', 32, t_p12, 'A' };
const PPPortInfo *const fe10_ptpg_entries[] = { &pg_803AD57C, &pg_803AA3D8, &pg_803AC330, &pg_803ACF5C, &pg_803ACD5C,
                                                &pg_803ACA94, &pg_803AD0D4, &pg_803AC7F4, &pg_803AC54C, &pg_803AB5FC, &pg_803ABEC8, &pg_803AB848, &pg_803AAF0C, NULL };
/* the oracle-validated subset registered in production (batch 15 drafts, docs/104): all seven (V3; fe10 oracle
 * targets pg*; implicit inputs 0x803AC330 a0 / f12 and 0x803ACF5C s4: ported/test/ipa_maps.txt) */
const PPPortInfo *const fe10_ptpg_validated[] = { &pg_803AD57C, &pg_803AA3D8, &pg_803AC330, &pg_803ACF5C, &pg_803ACD5C,
                                                  &pg_803ACA94, &pg_803AD0D4, &pg_803AC7F4, &pg_803AC54C, &pg_803AB5FC, &pg_803ABEC8, &pg_803AB848, &pg_803AAF0C, NULL };

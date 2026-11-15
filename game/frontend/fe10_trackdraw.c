/* gamecore/frontend/fe10_trackdraw.c — front-end overlay (image A): the three
 * UI draw callbacks of the SELECT TRACK screen (front-end state 0x80),
 * hand-ported 1:1 from the ROM disassembly (tools/playable/mdis.py ADDR fn
 * --dump dumps/load10/emu/c02_track.bin.gz), lane fedraw (docs/076 sec. 11).
 * Every ROM store and call is kept, in ROM order; every value (rodata floats,
 * strings, tables) is read from the mirror (no ROM data compiled in).
 * Registered for image A (origin 'A') by gamecore/ported/hand/fe10_adapters.c.
 *
 * The UI element walker calls each with a0 = the element E (0x40-byte
 * records 0x80146200.. in the captures; the callback pointer is E+0x28, the
 * id word E+0x2C, the pad index E+0x34 u16). Each returns 1.
 *
 * 0x803AE63C fe_td_venue_box (E), frame 0x40: venue-model box of row
 *   R = 0x803B6B14 + (id >> 16) * 0x40 (k = id & 0xF):
 *   shown = (K0 < R.f548 < K1 ? 1 : R.u8 57C == 0) (K0/K1 rodata 0x803B99D4/D8);
 *   0x80094F88 (E, shown) != 0 -> return 1. Else the screen position of
 *   R + 0x570 (0x800A6244 (0, R + 0x570, 0x80150B70, 0, sp + 0x34)):
 *   E.x (+0xE) = px - w/2, E.y (+0x10) = py - (h/4)/2 (w, h = E+0x14/+0x16),
 *   clip E+0x1C/0x1E/0x20/0x22 = 0, h/4 - 1, 0, w - 1; E.alpha (+0x18) =
 *   R.u8 57C (0xFF -> 0xFE); 0x803B99DC < R.f548: clip y range + h/2. Kind 1:
 *   clip y range + h/4 and, by id >> 16, the clip x end from the option
 *   value: 0xE (w-1) * s8 0x8013F1D8 / 3, 0xF / 4 (s8 0x80142726), 0x12 / 5
 *   (s8 0x80152030), 0x13 / 2 (s8 0x80150EFC). 0x80094EC8 (E).
 * 0x803AE940 fe_td_arrow (E), frame 0x38 (s0): the arrows / markers;
 *   id nibbles k0..k3 (bits 0, 4, 8, 12) kept at sp + 0x36/34/32/30.
 *   Hidden tests (each 0x80094F88 (E, flag), != 0 -> return 1): s32
 *   0x803B7714 == 1; k2 == 1: k1 == 2; k2 == 0: k1 == 2: top row s16
 *   0x803BA878 == 0, k1 == 3: rows s16 0x803BA898 - top < 5.
 *   0x800EF5B0 (E, word 0x803B8294 [k3 * 2 + sel], 1), sel = s8 0x803BA908
 *   != 0 or k1 >= 2. k0 != 0: E.alpha = (u8)(0x800BEA30 () * 255).
 *   Position from the s16 pair 0x803B9224 [k2 * 4 + k1]: E.x = x - w/2,
 *   E.y = y - h/2. k2 == 0: 0x800B42F0 (0xB); k1 == 0: E.x -= 0x800B3FA4
 *   (string of the cursor row's kind, -1); k1 == 0 / 1: E.y += 13 *
 *   (cursor 0x803BA85A - top). k1 == 1: E+0x19 = 1; k1 == 3: pad record
 *   0x80140BF0 [E.u16 34] +0x15 |= 8. 0x80094EC8 (E).
 * 0x803AECE4 fe_td_text (E), frame 0xD8 (s0..s7, fp): the text layer, only
 *   while 0x803B7714 == 1: begin (0x800B65B4 0.0, 0x800B669C (0, 1)); the
 *   title at 0x803B75C4 (0x800A6244, 0x800B42F0 0xD, 0x800B74A0 1,
 *   0x800B4360 (buf, *(0x8017A4E4)+0xB4), centred by 0x800B71A0, 0x800B71D4);
 *   not attract and venue 5: the extra label *(0x8017A4E4)+0x3A0 left of the
 *   row-0 model (0x803B6B48 - 40 * 0.75 rodata 0x803B7720 * 0x803B771C).
 *   0x800B42F0 (0xB); per visible row i < s16 0x803BA898 (kind s16
 *   0x803BA8B0 [i], record R = 0x803B6B14 + kind * 0x40):
 *     A: R.f08 <= 0x803B99E0 or >= 0x803B99E4 with R.u8 3C != 0: alpha
 *        0x800ED66C (byte), position of R + 0x30, x - 35 * 0.75; colour by
 *        R.f08 < 0x803B99E8 (0x800BEA3C (*0x801146BC, *0x801146C0) by value,
 *        home slots sp+0/4; 0x800B74A0 1 / 0x16); the row name string
 *        *(0x8017A4F0) [kind + language] (0x800B71D4).
 *     B: R.f548 <= 0x803B99EC or >= 0x803B99F0 with R.u8 57C != 0: alpha,
 *        position of R + 0x570, colour by R.f548 < 0x803B99F4; then the
 *        value by kind (jump table 0x803B99F8, kinds 0..20, others none):
 *        0 venue name 0x8011A8D8 [venue]; 1 string table + s8 0x801426EC;
 *        2 / 5 / 6 / 7 / 9 / 10 / 17 sprintf of 0x80152734 / option bytes
 *        0x80146128+2.. / 0x80142724; 3 / 8 / 4 / 11 / 12 / 13 / 20 on/off
 *        or 3-way strings from the option bytes / s8 0x80152570 / 0x80142760,
 *        13 in mode 3 from 0x801543DA [5 * s8 0x80154628].
 *   end: 0x800B669C (0, 3), 0x800ED66C (-1.0), 0x800B65B4 (-1.0).
 *
 * fe10-mutate targets: tdbox,tdarrow,tdtext ; funcs: half,quarter,fe_td_venue_box,fe_td_arrow,colour,text_row,put,onoff,printv,row_value,fe_td_text */
#include "ported/rt/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
#define F pp_af

#define ROWREC(k) (0x803B6B14u + ((u32)(k) << 6))   /* 0x40-byte row records */
#define SCRN   0x80150B70u                           /* screen camera of 0x800A6244 */
#define SHOWN  0x803B7714u
#define CURSOR 0x803BA85Au
#define TOP    0x803BA878u
#define NROWS  0x803BA898u
#define KIND   0x803BA8B0u
#define STRS   0x8017A4E0u                           /* +4 strings, +0xC / +0x10 string index / table */

static s32 half(s32 v) { return v / 2; }
static s32 quarter(s32 v) { return v / 4; }

u32 fe_td_venue_box(u32 e)
{
    PP_FRAME_ROM(fp, 0x40);
    u32 v = pp_ld_u32(e + 0x2C);
    u32 t2 = v >> 16;
    u32 t1 = (t2 << 6) + 0x803B6B14u;
    f32 f0 = pp_ld_f32(t1 + 0x548);
    u32 kd = v & 0xF;
    pp_st_u32(fp + 0x3C, kd);
    u32 a1;
    if (pp_ld_f32(0x803B99D4u) < f0 && f0 < pp_ld_f32(0x803B99D8u)) a1 = 1;
    else a1 = pp_ld_u8(t1 + 0x57C) == 0;
    pp_st_u32(fp + 0x40, e);
    pp_st_u32(fp + 0x2C, t1);
    pp_st_u32(fp + 0x38, t2);
    if (CI(0x80094F88u, "ii", "input_new_data_wrapper", 2, A(e), A(a1)) != 0) return 1;
    CV(0x800A6244u, "iiiii", "title_pos_calc", 5, A(0), A(t1 + 0x570), A(SCRN), A(0), A(fp + 0x34));
    s32 w = pp_ld_s16(e + 0x14), h = pp_ld_s16(e + 0x16);
    pp_st_s16(e + 0xE, (s16)(pp_ld_s16(fp + 0x34) - half(w)));
    s32 hq = quarter(h);
    pp_st_s16(e + 0x10, (s16)(pp_ld_s16(fp + 0x36) - half(hq)));
    pp_st_s16(e + 0x1C, 0);
    pp_st_s16(e + 0x1E, (s16)(hq - 1));
    pp_st_s16(e + 0x20, 0);
    pp_st_s16(e + 0x22, (s16)(w - 1));
    u8 al = pp_ld_u8(t1 + 0x57C);
    pp_st_u8(e + 0x18, al);
    if (al == 0xFF) pp_st_u8(e + 0x18, 0xFE);
    if (pp_ld_f32(0x803B99DCu) < pp_ld_f32(t1 + 0x548)) {
        s32 h2 = half(pp_ld_s16(e + 0x16));
        s32 y0 = pp_ld_s16(e + 0x1C), y1 = pp_ld_s16(e + 0x1E);
        pp_st_s16(e + 0x1C, (s16)(y0 + h2));
        pp_st_s16(e + 0x1E, (s16)(y1 + h2));
    }
    if (kd == 1) {
        s32 h4 = quarter(pp_ld_s16(e + 0x16));
        s32 y0 = pp_ld_s16(e + 0x1C), y1 = pp_ld_s16(e + 0x1E);
        pp_st_s16(e + 0x1C, (s16)(y0 + h4));
        pp_st_s16(e + 0x1E, (s16)(y1 + h4));
        s32 wm = pp_ld_s16(e + 0x14) - 1;
        if (t2 == 0xE) pp_st_s16(e + 0x22, (s16)((s32)((u32)wm * (u32)(s32)pp_ld_s8(0x8013F1D8u)) / 3));
        else if (t2 == 0xF) pp_st_s16(e + 0x22, (s16)quarter((s32)((u32)wm * (u32)(s32)pp_ld_s8(0x80142726u))));
        else if (t2 == 0x12) pp_st_s16(e + 0x22, (s16)((s32)((u32)wm * (u32)(s32)pp_ld_s8(0x80152030u)) / 5));
        else if (t2 == 0x13) pp_st_s16(e + 0x22, (s16)half((s32)((u32)wm * (u32)(s32)pp_ld_s8(0x80150EFCu))));
    }
    CV(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, A(e));
    return 1;
}

u32 fe_td_arrow(u32 e)
{
    PP_FRAME_ROM(fp, 0x38);
    u32 v = pp_ld_u32(e + 0x2C);
    u32 a1 = pp_ld_u32(SHOWN);
    /* the id nibbles, kept in the frame (sp + 0x36 / 34 / 32 / 30) and re-read from there by the ROM;
     * the frame is private, so the port keeps them in locals as well */
    s32 k0 = (s32)(v & 0xF), k1 = (s32)((v >> 4) & 0xF), k2 = (s32)((v >> 8) & 0xF), k3 = (s32)((v >> 12) & 0xF);
    pp_st_s16(fp + 0x36, (s16)k0);
    pp_st_s16(fp + 0x34, (s16)k1);
    pp_st_s16(fp + 0x32, (s16)k2);
    pp_st_s16(fp + 0x30, (s16)k3);
    if (CI(0x80094F88u, "ii", "input_new_data_wrapper", 2, A(e), A(a1 == 1)) != 0) return 1;
    if (k2 == 1 && CI(0x80094F88u, "ii", "input_new_data_wrapper", 2, A(e), A(k1 == 2)) != 0) return 1;
    if (k2 == 0) {
        if (k1 == 2) {
            s32 top = pp_ld_s16(TOP);
            if (CI(0x80094F88u, "ii", "input_new_data_wrapper", 2, A(e), A(top == 0)) != 0) return 1;
        } else if (k1 == 3) {
            s32 d = pp_ld_s16(NROWS) - pp_ld_s16(TOP);
            if (CI(0x80094F88u, "ii", "input_new_data_wrapper", 2, A(e), A(d < 5)) != 0) return 1;
        }
    }
    s32 sel = pp_ld_s8(0x803BA908u) != 0;
    if (sel == 0) sel = !(k1 < 2);
    u32 str = pp_ld_u32(0x803B8294u + ((u32)k3 << 3) + ((u32)(s32)(s16)sel << 2));
    CV(0x800EF5B0u, "iii", "func_800EF5B0", 3, A(e), A(str), A(1));
    if (k0 != 0) {
        f32 f0 = pp_call_f(0x800BEA30u, "", "func_800BEA30", 0);
        f32 f6 = f0 * 255.0f;
        pp_st_u8(e + 0x18, pp_f2i_u8(f6));
    }
    u32 v1 = (u32)k1 << 2;
    u32 pos = ((u32)k2 << 4) + v1 + 0x803B9224u;
    pp_st_s16(e + 0xE, (s16)(pp_ld_s16(pos) - half(pp_ld_s16(e + 0x14))));
    pp_st_s16(e + 0x10, (s16)(pp_ld_s16(pos + 2) - half(pp_ld_s16(e + 0x16))));
    if (k2 == 0) {
        pp_st_u32(fp + 0x24, v1);    /* spill across the call */
        CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
        if (v1 == 0) {
            s32 cur = pp_ld_s16(CURSOR);
            u32 idx = pp_ld_u32(STRS + 0xC);
            s32 kind = pp_ld_s16(KIND + ((u32)cur << 1));
            u32 tab = pp_ld_u32(STRS + 0x10);
            u32 lang = pp_ld_u16(idx + 2);
            u32 s = pp_ld_u32(tab + ((u32)kind << 2) + (lang << 2));
            u32 wd = CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s), A(0xFFFFFFFFu));
            pp_st_s16(e + 0xE, (s16)(pp_ld_s16(e + 0xE) - (s32)wd));
        }
        if (v1 == 0 || v1 == 4) {
            s32 d = pp_ld_s16(CURSOR) - pp_ld_s16(TOP);
            pp_st_s16(e + 0x10, (s16)(pp_ld_s16(e + 0x10) + d * 13));
        }
    }
    if (v1 == 4) pp_st_u8(e + 0x19, 1);
    else if (v1 == 0xC) {
        u32 p = ((u32)pp_ld_u16(e + 0x34) << 5) + 0x80140BF0u;
        pp_st_u8(p + 0x15, (u8)(pp_ld_u8(p + 0x15) | 8));
    }
    CV(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, A(e));
    return 1;
}

/* the colour of a row part (0x800BEA3C with the 8-byte colour 0x801146BC passed
 * by value: also in the home slots sp+0 / sp+4) and 0x800B74A0 (1 near, 0x16 far) */
static void colour(u32 fp, int near)
{
    pp_st_u32(fp + 0, pp_ld_u32(0x801146BCu));
    u32 a1 = pp_ld_u32(0x801146C0u);
    u32 a0 = pp_ld_u32(fp + 0);
    pp_st_u32(fp + 4, a1);
    CV(0x800BEA3Cu, "ii", "func_800BEA3C", 2, A(a0), A(a1));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(near ? 1 : 0x16));
}

/* part of a row at record R: alpha 0x800ED66C (byte), screen position of R + pos,
 * x - 35 * 0.75, colour by f < lim; returns x in *s1, y in *s2 */
static void text_row(u32 fp, u32 r, u32 pos, u32 foff, u32 limaddr, u32 alpha, s32 *s1, s32 *s2)
{
    f32 f12 = (f32)(s32)alpha;
    if ((s32)alpha < 0) f12 = f12 + 4294967296.0f;
    CV(0x800ED66Cu, "f", "func_800ED66C", 1, F(f12));
    CV(0x800A6244u, "iiiii", "title_pos_calc", 5, A(0), A(r + pos), A(SCRN), A(0), A(fp + 0x74));
    f32 k = 35.0f * pp_ld_f32(0x803B771Cu);
    f32 x = (f32)pp_ld_s16(fp + 0x74);
    f32 f = pp_ld_f32(r + foff);
    *s2 = pp_ld_s16(fp + 0x76);
    int near = f < pp_ld_f32(limaddr);
    *s1 = pp_f2i_s32(x - k);
    colour(fp, near);
}

static void put(s32 s1, s32 s2, u32 str)
{
    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)s1), A((u32)(s32)(s16)s2), A(str));
}

/* string table entry: *(0x8017A4F0) [idx(off) + on] */
static u32 onoff(u32 off, s32 on)
{
    u32 idx = pp_ld_u32(STRS + 0xC);
    u32 tab = pp_ld_u32(STRS + 0x10);
    return pp_ld_u32(tab + ((u32)on << 2) + ((u32)pp_ld_u16(idx + off) << 2));
}

static void printv(u32 fp, s32 s1, s32 s2, u32 fmt, s32 val)
{
    CV(0x80004990u, "iii", "sprintf", 3, A(fp + 0x7C), A(fmt), A((u32)val));
    put(s1, s2, fp + 0x7C);
}

static void row_value(u32 fp, s32 kind, s32 s1, s32 s2)
{
    u32 opt = 0x80146108u;
    if ((u32)kind >= 0x15) return;
    switch (kind) {   /* jump table 0x803B99F8 */
    case 0:
        put(s1, s2, pp_ld_u32(0x8011A8D8u + ((u32)(s32)pp_ld_s8(0x8014978Cu) << 2)));
        break;
    case 1: {
        u32 idx = pp_ld_u32(STRS + 0xC);
        s32 b = pp_ld_s8(0x801426ECu);
        u32 tab = pp_ld_u32(STRS + 0x10);
        put(s1, s2, pp_ld_u32(tab + ((u32)pp_ld_u16(idx + 0x46) << 2) + ((u32)b << 2)));
        break;
    }
    case 2: printv(fp, s1, s2, 0x803B9244u, pp_ld_s16(0x80152734u)); break;
    case 3: {
        s32 b = pp_ld_s8(opt + 0x20);
        u32 s;
        if (b == 0) s = pp_ld_u32(pp_ld_u32(STRS + 4) + 0x340);
        else if (b == 1) s = pp_ld_u32(pp_ld_u32(STRS + 4) + 0x208);
        else s = pp_ld_u32(pp_ld_u32(STRS + 4) + 0x30);
        put(s1, s2, s);
        break;
    }
    case 4: put(s1, s2, onoff(0x48, pp_ld_s8(opt + 0x21) != 0)); break;
    case 5: printv(fp, s1, s2, 0x803B9248u, pp_ld_s8(opt + 0x22)); break;
    case 6: printv(fp, s1, s2, 0x803B924Cu, pp_ld_s8(opt + 0x23)); break;
    case 7: printv(fp, s1, s2, 0x803B9250u, pp_ld_s8(opt + 0x24)); break;
    case 8:
        if (pp_ld_s8(opt + 0x25) == 1) put(s1, s2, pp_ld_u32(pp_ld_u32(STRS + 4) + 0x340));
        else put(s1, s2, pp_ld_u32(pp_ld_u32(STRS + 4) + 0x208));
        break;
    case 9: printv(fp, s1, s2, 0x803B9254u, pp_ld_s8(opt + 0x26)); break;
    case 10: printv(fp, s1, s2, 0x803B9258u, pp_ld_s8(opt + 0x27)); break;
    case 11: put(s1, s2, onoff(0x20, pp_ld_s8(opt + 0x28) != 0)); break;
    case 12: put(s1, s2, onoff(0x20, pp_ld_s8(0x80152570u) != 0)); break;
    case 13:
        if (pp_ld_u32(0x8014A110u) == 3) {
            s32 p = pp_ld_s8(0x80154628u);
            put(s1, s2, onoff(0x20, pp_ld_u8(0x801543DAu + (u32)p * 5u) != 0));
        } else {
            s32 b = pp_ld_s8(opt + 0x1C);
            if (b == 2) {
                u32 idx = pp_ld_u32(STRS + 0xC);
                u32 tab = pp_ld_u32(STRS + 0x10);
                put(s1, s2, pp_ld_u32(tab + ((u32)pp_ld_u16(idx + 0x24) << 2) + 8));
            } else put(s1, s2, onoff(0x20, b != 0));
        }
        break;
    case 17: printv(fp, s1, s2, 0x803B925Cu, pp_ld_s16(0x80142724u)); break;
    case 20: put(s1, s2, onoff(0x20, pp_ld_s8(0x80142760u) != 0)); break;
    default: break;
    }
}

u32 fe_td_text(u32 e)
{
    PP_FRAME_ROM(fp, 0xD8);
    pp_st_u32(fp + 0xD8, e);
    if (pp_ld_u32(SHOWN) != 1) return 1;
    CV(0x800B65B4u, "f", "render_helper", 1, F(0.0f));
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(1));
    CV(0x800A6244u, "iiiii", "title_pos_calc", 5, A(0), A(0x803B75C4u), A(SCRN), A(0), A(fp + 0x74));
    s32 s1 = pp_ld_s16(fp + 0x74), s2 = pp_ld_s16(fp + 0x76);
    CI(0x800B42F0u, "i", "object_create", 1, A(0xD));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 s4 = fp + 0x7C;
    CV(0x800B4360u, "ii", "fcvt_wrapper", 2, A(s4), A(pp_ld_u32(pp_ld_u32(STRS + 4) + 0xB4)));
    u32 x = CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s4), A((u32)(s32)(s16)s1));
    put((s32)x, s2, s4);
    if (pp_ld_s8(0x80156994u) == 0 && pp_ld_s8(0x8014978Cu) == 5) {
        f32 f16 = pp_ld_f32(0x803B7720u) * pp_ld_f32(0x803B771Cu);
        f32 f0 = pp_ld_f32(0x803B6B14u + 0x34);
        pp_st_f32(fp + 0x70, pp_ld_f32(0x803B6B14u + 0x38));
        pp_st_f32(fp + 0x68, 0.0f);
        pp_st_f32(fp + 0x6C, f0 - f16);
        CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
        CV(0x800A6244u, "iiiii", "title_pos_calc", 5, A(0), A(fp + 0x68), A(SCRN), A(0), A(fp + 0x74));
        u32 str = pp_ld_u32(pp_ld_u32(STRS + 4) + 0x3A0);
        s1 = pp_ld_s16(fp + 0x74); s2 = pp_ld_s16(fp + 0x76);
        pp_st_u32(fp + 0x78, str);
        CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0x16));
        x = CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(str), A((u32)(s32)(s16)s1));
        put((s32)x, s2, str);
    }
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    pp_st_u32(fp + 0xCC, 0);
    u32 s6 = KIND;
    for (s32 i = 0; i < pp_ld_s16(NROWS); s6 += 2) {
        s32 kind = pp_ld_s16(s6);
        u32 r = ROWREC(kind);
        f32 f0 = pp_ld_f32(r + 8);
        pp_st_u32(fp + 0x64, (u32)kind);
        if (f0 <= pp_ld_f32(0x803B99E0u) || pp_ld_f32(0x803B99E4u) <= f0) {
            u32 al = pp_ld_u8(r + 0x3C);
            if (al != 0) {
                text_row(fp, r, 0x30, 8, 0x803B99E8u, al, &s1, &s2);
                u32 idx = pp_ld_u32(STRS + 0xC);
                s32 k2 = pp_ld_s16(s6);
                u32 tab = pp_ld_u32(STRS + 0x10);
                put(s1, s2, pp_ld_u32(tab + ((u32)k2 << 2) + ((u32)pp_ld_u16(idx + 2) << 2)));
            }
        }
        f0 = pp_ld_f32(r + 0x548);
        if (f0 <= pp_ld_f32(0x803B99ECu) || pp_ld_f32(0x803B99F0u) <= f0) {
            u32 al = pp_ld_u8(r + 0x57C);
            if (al != 0) {
                text_row(fp, r, 0x570, 0x548, 0x803B99F4u, al, &s1, &s2);
                row_value(fp, kind, s1, s2);
            }
        }
        i++;
        pp_st_u32(fp + 0xCC, (u32)i);
    }
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    CV(0x800ED66Cu, "f", "func_800ED66C", 1, F(-1.0f));
    CV(0x800B65B4u, "f", "render_helper", 1, F(-1.0f));
    return 1;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_box(const PPArg *a) { RET0; r.i = fe_td_venue_box(a[0].v.i); return r; }
static PPRet t_arrow(const PPArg *a) { RET0; r.i = fe_td_arrow(a[0].v.i); return r; }
static PPRet t_text(const PPArg *a) { RET0; r.i = fe_td_text(a[0].v.i); return r; }
static const PPPortInfo e_box = { "fe_td_venue_box", 0x803AE63Cu, "i", 'i', 32, t_box, 'A' };
static const PPPortInfo e_arrow = { "fe_td_arrow", 0x803AE940u, "i", 'i', 32, t_arrow, 'A' };
static const PPPortInfo e_text = { "fe_td_text", 0x803AECE4u, "i", 'i', 32, t_text, 'A' };
const PPPortInfo *const fe10_trackdraw_entries[] = { &e_box, &e_arrow, &e_text, NULL };

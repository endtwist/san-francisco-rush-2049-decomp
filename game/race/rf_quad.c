/* gamecore/race/rf_quad.c — hand decompilation of the per-car ground quad task 0x8008C884
 * (ROM 0x8008C884..0x8008D083, 2 048 B; decomp label "entity_render_setup"), docs/082 sec. 1.
 *
 *   void rf_car_quad(u32 task, u32 a1)      a0 = task record, a1 unused (spilled only)
 *
 * Reached through the physics object list 0x800B0868 as fn(task, 1); in a battle the task
 * records sit in the player records (rec+0x218, fn at rec+0x22C). Task: s16 +4 = view k,
 * s16 +6 = draw slot j (0x58-byte records at 0x8015B268), s16 +8 = car i.
 * rec = 0x80152818 + i*0x3B8, car = 0x8014A250 + i*0x808, mode = s32 0x8014A110.
 *
 * Hidden (slot+2 |= 0x8000, return) unless s8 [0x801613A8] != 0, bit 22 of [0x801174B4] is
 * set, and (rec+0x358 == 0 and car+0x6C4 < 0, or mode != 6).
 * Colour: the frame word sp+0x70 = [0x8011B578]; battle (mode 6) with rec+0x38C bit 0:
 * alpha sp+0x73 = rec+0x3A1 (rec+0x3A2 == 1 or 2) else [0x8011B56C + s8 rec+0x3A0], at least
 * 0x20. Car kind 2 (car+0x7CC): rgb = [0x8011B558 + 4*c] with c = slot s16 car+0x7C6
 * (battle: c = s8 [0x8012E67C + slot]); alpha capped at 0x70 when s8 [0x801613C0 + 4*slot + k]
 * != 0; mode 2 and i > 0: alpha 0x80. Other cars: rgb = [0x8011B568..6A].
 * d = rec pos (+8) - view k pos (0x80150B70 + k*0x98, +0x24).
 * Battle: 0x8008C544(&d, sp+0x80, view) (d in the view frame), a = 0x8008C768(-x, z); size
 * from the view's 0x8017A510 + k*0x48 record (+0xC, +0x10) and the camera count s8
 * [0x8017A63C] (>= 2: 16.5 / 0.75, else 14.5 / [0x80123908]); three angle bands
 * ([0x80123910..0x80123934]) give the offsets (x, y) and the first corner index; outside
 * them the non-battle path runs. Corners = table 0x8011AD90 (4 x 12 B) + (x, -y), z = the
 * scale [0x80123904] / view+0xC.
 * Non-battle: m = |d| / 25 (0x8008B3C8); each corner = 0x8008C544(table + 12c, sp+0x80 + 12c,
 * view + 0x30) scaled by m around the car: (pos.x + o.x*m, pos.y + o.y*m + m + 5, pos.z +
 * o.z*m).
 * Then 0x8008C074(slot j, 4, sp+0x80, 0, sp+0x70, (1 << k) | (mode 6 ? 0x3610 / 0x3600 :
 * 0x1600), 0).
 * The frame is the ROM's (PP_FRAME_ROM 0xB8: corners at sp+0x80, colour at sp+0x70, the
 * stack arguments at sp+0x10..0x18). The ROM spills a0 / a1 into the caller's home slots
 * (entry sp+0 / +4) and reloads a0 from there: not mirrored. 25, 19, 16.5, 14.5, 5, 1, 0.75
 * are lui immediates; every table / band constant is read from the mirror. */
#include "race/raceframe.h"

#define RF(a)  pp_ld_f32(a)
#define WF(a, v) pp_st_f32((a), (v))
#define G_MODE 0x8014A110u
#define SLOTS  0x8015B268u
#define CORNER 0x8011AD90u

static void quad_draw(u32 task, u32 fp, u32 flags_lo)
{
    s32 k = pp_ld_s32(fp + 0x78);
    u32 slot = SLOTS + (u32)((s32)pp_ld_s16(task + 6) * 0x58);
    pp_call_v(0x8008C074u, "iiiiiii", "func_8008C074", 7, pp_ai(slot), pp_ai(4), pp_ai(fp + 0x80), pp_ai(0),
              pp_ai(fp + 0x70), pp_ai((1u << ((u32)k & 31u)) | flags_lo), pp_ai(0));
}

void rf_car_quad(u32 task, u32 a1)
{
    PP_FRAME_ROM(fp, 0xB8);
    (void)a1;
    s32 i = pp_ld_s16(task + 8);
    u32 rec = 0x80152818u + (u32)(i * 0x3B8);
    u32 car = 0x8014A250u + (u32)(i * 0x808);
    s8 on = pp_ld_s8(0x801613A8u);
    pp_st_s32(fp + 0x78, pp_ld_s16(task + 4));
    pp_st_u32(fp + 0x70, pp_ld_u32(0x8011B578u));
    int hide;
    if (on == 0 || (s32)(pp_ld_u32(0x801174B4u) << 9) >= 0) hide = 1;
    else if (pp_ld_s8(rec + 0x358) == 0 && pp_ld_s16(car + 0x6C4) < 0) hide = 0;
    else hide = pp_ld_s32(G_MODE) == 6;
    if (hide) {
        u32 s = SLOTS + (u32)((s32)pp_ld_s16(task + 6) * 0x58);
        pp_st_u16(s + 2, (u16)(pp_ld_u16(s + 2) | 0x8000));
        return;
    }
    s32 mode = pp_ld_s32(G_MODE);
    if (mode == 6 && (pp_ld_u32(rec + 0x38C) & 1)) {
        s8 v = pp_ld_s8(rec + 0x3A2);
        u8 c;
        if (v == 1 || v == 2) c = pp_ld_u8(rec + 0x3A1);
        else c = pp_ld_u8(0x8011B56Cu + (u32)(s32)pp_ld_s8(rec + 0x3A0));
        pp_st_u8(fp + 0x73, c);
        if (pp_ld_u8(fp + 0x73) < 0x20) pp_st_u8(fp + 0x73, 0x20);
    }
    if (pp_ld_s8(car + 0x7CC) == 2) {
        for (u32 b = 0; b < 3; b++) {
            s32 c = pp_ld_s16(car + 0x7C6);
            if (mode == 6) c = pp_ld_s8(0x8012E67Cu + (u32)c);
            pp_st_u8(fp + 0x70 + b, pp_ld_u8(0x8011B558u + (u32)(c * 4) + b));
        }
        s32 sl = pp_ld_s16(car + 0x7C6);
        s32 kw = pp_ld_s32(fp + 0x78);
        if (pp_ld_s8(0x801613C0u + (u32)(sl * 4 + kw)) != 0 && !(pp_ld_u8(fp + 0x73) < 0x71))
            pp_st_u8(fp + 0x73, 0x70);
        if (mode == 2 && pp_ld_s16(task + 8) > 0) pp_st_u8(fp + 0x73, 0x80);
    } else {
        u8 r = pp_ld_u8(0x8011B568u), g = pp_ld_u8(0x8011B569u), bl = pp_ld_u8(0x8011B56Au);
        pp_st_u8(fp + 0x70, r); pp_st_u8(fp + 0x71, g); pp_st_u8(fp + 0x72, bl);
    }
    s32 k = pp_ld_s32(fp + 0x78);
    u32 view = 0x80150B70u + (u32)(k * 0x98);
    u32 d = fp + 0x64, out = fp + 0x80;
    WF(d + 0, RF(rec + 0x08) - RF(view + 0x24));
    WF(d + 4, RF(rec + 0x0C) - RF(view + 0x28));
    WF(d + 8, RF(rec + 0x10) - RF(view + 0x2C));
    if (mode == 6) {
        pp_call_v(0x8008C544u, "iii", "func_8008C544", 3, pp_ai(d), pp_ai(out), pp_ai(view));
        f32 a = pp_call_f(0x8008C768u, "ff", "func_8008C768", 2, pp_af(-RF(out + 0)), pp_af(RF(out + 8)));
        s32 kk = pp_ld_s32(fp + 0x78);
        s8 ncam = pp_ld_s8(0x8017A63Cu);
        u32 vr = 0x8017A510u + (u32)(kk * 0x48);
        f32 f18 = RF(vr + 0x0C);
        f32 z = RF(0x80123904u) / f18;
        f32 s34, s48, s4c;
        if (!(ncam < 2)) { s4c = 16.5f; s34 = RF(vr + 0x10); s48 = s34 * 0.75f; }
        else { s4c = 14.5f; f32 f4 = RF(0x80123908u); s34 = RF(vr + 0x10); s48 = s34 * f4; }
        f32 f2c = RF(0x8012390Cu);
        f32 f2, f14, f16, f0;
        int v;
        int band;   /* 0: LCFC, 1: LD94, 2: non-battle */
        if (a < (-f18) * f2c && RF(0x80123910u) < a) {
            f16 = RF(0x80123914u); f14 = -a; v = 3; f2 = (f18 * f16) * 19.0f; band = 1;
        } else if (a < RF(0x80123918u)) {
            f14 = a + RF(0x8012391Cu); band = 0;
        } else if (RF(0x80123920u) < a) {
            f14 = a - RF(0x80123924u); band = 0;
        } else if (f18 * f2c < a && a < RF(0x8012392Cu)) {
            f16 = RF(0x80123930u); v = 1; f2 = (f18 * f16) * -19.0f; f14 = a; band = 1;
        } else band = 2;
        if (band != 2) {
            if (band == 0) {
                f16 = RF(0x80123928u);
                v = 0;
                f2 = ((f18 * f16) * 19.0f * f14) * f16;
                f0 = (s34 * f16) * s4c;
            } else {
                f32 num = ((s34 * f16) * s4c) * (f14 - s48);
                f32 den = 1.0f / (RF(0x80123934u) - s48);
                f0 = num * den;
            }
            int ix = v;
            for (u32 c = 0; c < 4; c++) {
                u32 o = out + (u32)ix * 12u;
                WF(o + 0, RF(CORNER + 12 * c) + f2);
                WF(o + 8, z);
                WF(o + 4, RF(CORNER + 12 * c + 4) - f0);
                ix = (ix + 1) & 3;
            }
            quad_draw(task, fp, 0x3610u);
            return;
        }
    }
    /* non-battle (also the battle angles outside the three bands) */
    {
        f32 mag = pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai(d));
        f32 m = mag / 25.0f;
        for (u32 c = 0; c < 4; c++) {
            u32 o = out + 12 * c;
            pp_call_v(0x8008C544u, "iii", "func_8008C544", 3, pp_ai(CORNER + 12 * c), pp_ai(o), pp_ai(view + 0x30));
            WF(o + 0, RF(rec + 0x08) + RF(o + 0) * m);
            WF(o + 4, ((RF(rec + 0x0C) + RF(o + 4) * m) + m) + 5.0f);
            WF(o + 8, RF(rec + 0x10) + RF(o + 8) * m);
        }
        quad_draw(task, fp, pp_ld_s32(G_MODE) == 6 ? 0x3600u : 0x1600u);
    }
}

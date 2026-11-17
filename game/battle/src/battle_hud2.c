/*
 * battle_hud2 — battle and stunt HUD: health bar, status and weapon icons, scorch marks, stunt box.
 *
 * b_80392FE4_healthbar is a HUD-object callback that draws a player's health bar in
 * colours by remaining health (above 0.8 green, 0.6 green to yellow, 0.4 yellow, below
 * that red ramp). b_80391650_status_icons and b_80391864_weapon_icons place a 3-D icon
 * per viewport for the player's status and weapon. b_80391B00_battle_icons draws the
 * battle icons per frame. b_8038A408_scorch_place places a scorch mark in the 25-handle
 * ring. b_80392894_stunt_hud draws the stunt-mode box: the combo and bonus text, the
 * score and the wings bonus. Several functions take `sp`, the N64 address their ROM frame
 * would have, because the ROM passes locals by address or reads a stack word it never
 * wrote; the C keeps those locals at the ROM's frame offsets. Float constants the ROM
 * loads from image-B data are read from the mirror.
 *
 * ROM: 0x80392FE4 (1332 bytes)  b_80392FE4_healthbar
 * ROM: 0x80391650 (532 bytes)  b_80391650_status_icons
 * ROM: 0x80391864 (668 bytes)  b_80391864_weapon_icons
 * ROM: 0x80391B00 (2380 bytes)  b_80391B00_battle_icons
 * ROM: 0x8038A408 (1220 bytes)  b_8038A408_scorch_place
 * ROM: 0x80392894 (1872 bytes)  b_80392894_stunt_hud
 */
#include "battle.h"
#include "bx_ext.h"
#include <math.h>

#define NVIEW()   BS16(0x80151AD0u)      /* viewport count */
#define NPLAYER() BS16(0x8014A108u)      /* active player count */

/* scene-object scale table: f32 at 0x8012E710 + handle * 0x44 */
static void obj_scale_set(s32 h, f32 v) { WF32(0x8012E710u + (u32)(h * 0x44), v); }

/* 0x800A6094 (decomp "car_lights_render"): draws a 3-D icon object into a
 * viewport: (viewport, s16[2] screen pos, camera 0x80150B70 + v*0x98,
 * f32 scale bits, sp10 -> object record). */
static void ext_800A6094(s32 v, u32 xy, u32 cam, f32 scale, u32 obj)
{
    u32 st[1] = { obj };
    ext_callN(0x800A6094u, (u32)v, xy, cam, f2u(scale), 1, st);
}
static u32 res_lookup(u32 name)          /* 0x80092E2C(name, 0, (s8)(bank - 1), 1) */
{
    return ext_80092E2C(name, 0, (s8)(BU8(0x80140BDCu) - 1), 1);
}

/* ------------------------------------------------------------------------
 * 0x80392FE4, 1,332 B, hand. Battle health bar: HUD-object callback (a0 =
 * object; installed in the HUD scripts at 0x80393E04.. and live objects at
 * 0x80146278..). Object +0x2C: bits 4..7 player, bits 0..3 kind.
 * Player beyond the active count: +0x28 = 0, 0x80094F88(obj, 1), and the
 * callee's v0 is returned unchanged. Otherwise the bar is centred on the
 * layout table 0x80394150 (32-B rows by viewport count, 8 B per player);
 * kind 0 sets bit 0 of pad_config[obj+0x34] +0x15; any other kind sizes the
 * bar by health (+0x386) / 800 and picks the colour pair (bright, dark) at
 * 0x80394280 + 8p: > 0.8 green, > 0.6 green->yellow ramp, > 0.4 yellow,
 * > 0.2 yellow->red ramp, else red; 0x80395060 + 24p +0x14 -> that pair,
 * obj+4 -> 0x80395060 + 24p. Then 0x80094EC8(obj); returns 1.
 * Validation: cases 92FE4_*.
 * ------------------------------------------------------------------------ */
s32 b_80392FE4_healthbar(u32 obj)
{
    u32 w2c = BU32(obj + 0x2C);
    s32 p = (s32)((w2c & 0xF0u) >> 4), kind = (s32)(w2c & 0xFu);
    s32 nv, x, y, w, h;
    u32 row, col;
    f32 frac;
    if (!(p < NPLAYER())) {
        WU32(obj + 0x28, 0);
        return (s32)ext_call4(0x80094F88u, obj, 1, 0, 0);
    }
    nv = NVIEW();
    row = 0x80394150u + (u32)(nv * 32) + (u32)(p * 8);
    x = BS32(row - 0x20);
    w = BS16(obj + 0x14);
    frac = (f32)BS16(player_addr(p) + PL_HEALTH) / 800.0f;
    h = BS16(obj + 0x16);
    WU16(obj + 0x0E, (u32)(x - w / 2));
    nv = NVIEW();
    y = BS32(0x80394150u + (u32)(nv * 32) + (u32)(p * 8) - 0x1C);
    WU16(obj + 0x10, (u32)(y - h / 2));
    if (kind == 0) {
        u32 pc = 0x80140BF0u + BU16(obj + 0x34) * 32u;
        WU8(pc + 0x15, BU8(pc + 0x15) | 1u);
    } else {
        f32 c08 = BF32(0x80394F54u);
        WU16(obj + 0x0E, (u32)(BS16(obj + 0x0E) + 8));
        WU16(obj + 0x20, 8);
        WU16(obj + 0x22, (u32)trunc_w_n64((f32)(w - 0x11) * frac + 8.0f));
        col = 0x80394280u + (u32)(p * 8);
        if (c08 < frac) {
            WU8(col, 0); WU8(col + 1, 0xE0); WU8(col + 2, 0);
            WU8(col + 4, 0); WU8(col + 5, 0x70); WU8(col + 6, 0);
        } else if (BF32(0x80394F58u) < frac) {
            f32 t = (c08 - frac) * 5.0f;
            WU8(col, cvt_u32_ido(t * 224.0f)); WU8(col + 1, 0xE0); WU8(col + 2, 0);
            WU8(col + 4, cvt_u32_ido(t * 112.0f)); WU8(col + 5, 0x70); WU8(col + 6, 0);
        } else if (BF32(0x80394F5Cu) < frac) {
            WU8(col, 0xE0); WU8(col + 1, 0xE0); WU8(col + 2, 0);
            WU8(col + 4, 0x70); WU8(col + 5, 0x70); WU8(col + 6, 0);
        } else {
            f32 c02 = BF32(0x80394F60u);
            if (c02 < frac) {
                f32 t = (frac - c02) * 5.0f;
                WU8(col, 0xE0); WU8(col + 1, cvt_u32_ido(t * 224.0f)); WU8(col + 2, 0);
                WU8(col + 4, 0x70); WU8(col + 5, cvt_u32_ido(t * 112.0f)); WU8(col + 6, 0);
            } else {
                WU8(col, 0xE0); WU8(col + 1, 0); WU8(col + 2, 0);
                WU8(col + 4, 0x70); WU8(col + 5, 0); WU8(col + 6, 0);
            }
        }
        {
            u32 rec = 0x80395060u + (u32)(p * 24);
            WU32(rec + 0x14, col);
            WU32(obj + 4, rec);
        }
    }
    ext_call4(0x80094EC8u, obj, 0, 0, 0);
    return 1;
}

/* ------------------------------------------------------------------------
 * 0x80391650, 532 B, hand (IPA: clobbers s0-s7/fp, frame 0x58). Battle
 * status icon per viewport v: slot 0x80395CD0 + v*0x34 (s16 shown kind,
 * s16 object handle, transform at +4, icon record at +0x28). Kind from the
 * player's status word +0x38C: 0 -> 0, bit 0 -> 1, bit 1 -> 2, any other
 * nonzero value keeps the previous viewport's kind — for viewport 0 that is
 * the word at sp+0x50, which the ROM reads uninitialised and writes back at
 * the end (carried state). On a kind change the old object
 * is released (0x80090254) and the handle cleared; a nonzero kind without an
 * object creates one from the name table 0x80393B68[kind] (0x80092E2C,
 * 0x8008E398, 0x8008AE8C(h,1,15), 0x8008B0D8(h,0,0x80393B74[v]), scale 1.5).
 * Every viewport: 0x8008B32C(cam, xf, 0x80394F08), 0x80090E9C(D_80116178,
 * xf), position from 0x80394210 (16-B rows by viewport count), drawn by
 * 0x800A6094 with scale 2.0. Returns 1. Validation: cases 91650_*.
 * ------------------------------------------------------------------------ */
s32 b_80391650_status_icons(u32 sp)
{
    s32 v, s6;
    u32 slot, xf, cam;
    f32 f22;
    if (NVIEW() <= 0) return 1;
    f22 = BF32(0x80394F08u);
    s6 = BS32(sp + 0x50);
    for (v = 0, slot = 0x80395CD0u, cam = 0x80150B70u; v < NVIEW(); v++, slot += 0x34, cam += 0x98) {
        u32 st = BU32(player_addr(v) + PL_FLAGS);
        s32 shown;
        xf = slot + 4;
        if (st == 0) s6 = 0;
        else if (st & 1) s6 = 1;
        else if (st & 2) s6 = 2;
        shown = BS16(slot);
        if (s6 != shown) {
            s32 h = BS16(slot + 2);
            if (h != -1) { ext_80090254(h); WU16(slot + 2, 0xFFFF); }
            WU16(slot, (u32)s6);
            shown = BS16(slot);
        }
        if (shown != 0 && BS16(slot + 2) == -1) {
            u32 r = res_lookup(BU32(0x80393B68u + (u32)(shown * 4)));
            WU16(slot + 2, ext_8008E398(r, xf, 0xFFFFFFFFu, 0));
            ext_8008AE8C((u32)BS16(slot + 2), 1, 0xF);
            ext_8008B0D8((u32)BS16(slot + 2), 0, BU32(0x80393B74u + (u32)(v * 4)));
            obj_scale_set(BS16(slot + 2), 1.5f);
        }
        ext_8008B32C(cam, xf, f22);
        ext_80090E9C_rot(BF32(0x80116178u), xf);
        {
            u32 e = 0x80394210u + (u32)(NVIEW() * 16) + (u32)(v * 4);
            WU16(sp + 0x54, (u32)BS16(e - 0x10));
            WU16(sp + 0x56, (u32)BS16(e - 0x0E));
            ext_800A6094(v, sp + 0x54, cam, 2.0f, slot + 0x28);
        }
    }
    WU32(sp + 0x50, (u32)s6);
    return 1;
}

/* ------------------------------------------------------------------------
 * 0x80391864, 668 B, hand (IPA, frame 0x58). Weapon icon per viewport v:
 * slot 0x80395C00 + v*0x34 (s16 shown weapon kind, s16 handle, transform
 * +4, icon record +0x28) follows the player's held kind +0x384. Kind 8
 * (none) shows nothing. Creating: sprite id lhu 0x801427C0[2*s1] with
 * s1 = 0xD8 + kind for kinds 0..7 (ROM jump table 0x80394F14); for a kind
 * >= 9 s1 keeps its previous value — for viewport 0 the word at sp+0x48,
 * read uninitialised and written back at the end (carried state, as
 * 0x80391650). 0x8008E398(id, xf, -1, 0x42000), colour word 0x803942A4 via
 * a stack copy (0x8008E06C), scale 1.5, 0x8008AE8C(h,1,15),
 * 0x8008B0D8(h,0,0x80393B74[v]). Kind 7 uses scale 0x80394F10 / draw 5.75,
 * others 0x80394F0C / 2.0; 0x80090E9C(D_80116178); layout 0x803941D0.
 * Returns 1. Validation: cases 91864_*.
 * ------------------------------------------------------------------------ */
s32 b_80391864_weapon_icons(u32 sp)
{
    s32 v, s1;
    u32 slot, xf, cam;
    f32 f28, f22;
    if (NVIEW() <= 0) return 1;
    f28 = BF32(0x80394F0Cu);
    f22 = BF32(0x80394F10u);
    s1 = BS32(sp + 0x48);
    for (v = 0, slot = 0x80395C00u, cam = 0x80150B70u; v < NVIEW(); v++, slot += 0x34, cam += 0x98) {
        u32 pl = player_addr(v);
        s32 kind = BS8(pl + PL_WEAPON), shown = BS16(slot);
        xf = slot + 4;
        if (kind != shown) {
            s32 h = BS16(slot + 2);
            if (h != -1) {
                ext_80090254(h);
                WU16(slot + 2, 0xFFFF);
                kind = BS8(pl + PL_WEAPON);
            }
            WU16(slot, (u32)kind);
            shown = BS16(slot);
        }
        if (shown != 8) {
            if (BS16(slot + 2) == -1) {
                WU32(sp + 0x44, BU32(0x803942A4u));
                if ((u32)shown < 8u) s1 = 0xD8 + shown;
                WU16(slot + 2, ext_8008E398(BU16(0x801427C0u + (u32)(s1 * 2)), xf, 0xFFFFFFFFu, 0x42000u));
                ext_8008E06C_obj_color(BS16(slot + 2), sp + 0x44);
                obj_scale_set(BS16(slot + 2), 1.5f);
                ext_8008AE8C((u32)BS16(slot + 2), 1, 0xF);
                ext_8008B0D8((u32)BS16(slot + 2), 0, BU32(0x80393B74u + (u32)(v * 4)));
                shown = BS16(slot);
            }
        }
        ext_8008B32C(cam, xf, shown == 7 ? f22 : f28);
        ext_80090E9C_rot(BF32(0x80116178u), xf);
        {
            u32 e = 0x803941D0u + (u32)(NVIEW() * 16) + (u32)(v * 4);
            s32 k = BS16(slot);
            WU16(sp + 0x54, (u32)BS16(e - 0x10));
            WU16(sp + 0x56, (u32)BS16(e - 0x0E));
            ext_800A6094(v, sp + 0x54, cam, k == 7 ? 5.75f : 2.0f, slot + 0x28);
        }
    }
    WU32(sp + 0x48, (u32)s1);
    return 1;
}

/* ------------------------------------------------------------------------
 * 0x80391B00, 2,380 B, hand (game caller 0x800B80B0; frame 0x150).
 * Gm 6 (battle): weapon icons 0x80391864 and status icons 0x80391650 (both
 * called with sp - 0x58), then a team coin per viewport: slot 0x80395DA0 +
 * v*0x34 (s16 handle, transform +4, record +0x28); created from the name
 * table 0x803942A8 indexed by the car's team s8 0x8012E67C[v] (the ROM copies
 * the 4 names to sp+0x130 and indexes that copy; it also builds an unused
 * RGBA word from 0x80394270 at sp+0x12C), scale 1.5, 0x8008AE8C(h,1,15),
 * 0x8008B0D8(h,0,0x80393B74[v]); scaled 0x80394F34 (< 3 players) or
 * 0x80394F3C, rotated 0x80090F44(0x80394F38), drawn at 0x803940D0.
 * Gm 4 (stunt): unless state 0x801174B4 & 0x7C03FFFE or pause 0x801170FC,
 * per player p (stunt record 0x80152038 + 0x78p): alpha = (1 - (clock -
 * +4) / 0x80394F48) * 255 while +2 is set (else 255), clamped at 0; with a
 * combo running (+0 set) and either < 0x80394F4C s old or +0x18 set, each of
 * the 10 stunt kinds k with a nonzero count (+0x34+2k, refreshed from
 * +0x20+2k while +0x74 == 0) gets an icon "%sG1" of name 0x80393B40[k] in the
 * player's 10-slot ring 0x803950C0 + 0x2D0p (0x48 B per slot, 11 = free):
 * a new icon flies in from 0x80393FD0 to 0x80115F28 (row offset -0x1C /
 * -0x10 / -0xC by viewport count) and pushes the older ones up by 0x12 / 8;
 * each icon interpolates over 0.5 s (0x8002EB94 frame time), is drawn with
 * 0x800A6094 and scaled 0x80394F44 or 0x80394F40 (2 viewports), alpha into
 * the colour word 0x803942A0. Otherwise, with +0x18 clear, the record and
 * ring are reset (handles released). Validation: cases 91B00_*.
 * ------------------------------------------------------------------------ */
void b_80391B00_battle_icons(u32 sp)
{
    s32 gm = BS32(0x8014A110u);
    if (gm == 6) {
        s32 v, s6;
        u32 s1, s2, s5, s7;
        WU32(sp, 0);
        b_80391864_weapon_icons(sp - 0x58);
        WU32(sp, 0);
        b_80391650_status_icons(sp - 0x58);
        if (NVIEW() > 0) {
            f32 f24 = BF32(0x80394F34u), f22 = BF32(0x80394F38u), f20 = BF32(0x80394F3Cu);
            for (v = 0, s1 = 0x80395DA0u, s2 = 0x80395DA4u, s5 = 0x80150B70u, s6 = 0, s7 = 0x80395DC8u;
                 v < NVIEW(); v++, s1 += 0x34, s2 += 0x34, s5 += 0x98, s6 += 8, s7 += 0x34) {
                if (BS16(s1) == -1) {
                    u32 fp = sp + 0x130, cr;
                    s32 team;
                    WU32(fp, BU32(0x803942A8u));
                    WU32(fp + 4, BU32(0x803942ACu));
                    WU32(fp + 8, BU32(0x803942B0u));
                    WU32(fp + 12, BU32(0x803942B4u));
                    team = BS8(CAR_TEAM_TABLE + (u32)v);
                    cr = 0x80394270u + (u32)(team * 4);
                    WU8(sp + 0x12D, BU8(cr + 1));
                    WU8(sp + 0x12F, 0xFF);
                    WU8(sp + 0x12C, BU8(cr));
                    WU8(sp + 0x12E, BU8(cr + 2));
                    WU16(s1, ext_8008E398(res_lookup(BU32(fp + (u32)(team * 4))), s2, 0xFFFFFFFFu, 0));
                    obj_scale_set(BS16(s1), 1.5f);
                    ext_8008AE8C((u32)BS16(s1), 1, 0xF);
                    ext_8008B0D8((u32)BS16(s1), 0, BU32(0x80393B74u + (u32)(v * 4)));
                }
                ext_8008B32C(s5, s2, NPLAYER() < 3 ? f24 : f20);
                ext_80090F44_rot(f22, s2);
                {
                    u32 row = 0x803940D0u + (u32)(NVIEW() * 32) + (u32)s6;
                    WU16(sp + 0x144, BU32(row - 0x20));
                    WU16(sp + 0x146, BU32(row - 0x1C));
                    WU32(sp + 0x10, s7);
                    ext_800A6094(v, sp + 0x144, s5, 2.0f, s7);
                }
            }
        }
        gm = BS32(0x8014A110u);
    }
    if (gm != 4) return;
    WU32(sp + 0xD0, BU32(0x803942A0u));
    if ((BU32(0x801174B4u) & 0x7C03FFFEu) != 0) return;
    if (BU32(0x801170FCu) != 0) return;
    {
        s32 p, np = NPLAYER();
        u32 rec;
        f32 f28, f24;
        if (np <= 0) return;
        f28 = BF32(0x80394F40u);
        f24 = BF32(0x80394F44u);
        for (p = 0, rec = 0x80152038u; p < np; p++, rec += 0x78) {
            f32 f26;
            u32 alpha, ring = 0x803950C0u + (u32)(p * 0x2D0);
            s32 reset = 0;
            if (BS16(rec + 2) != 0)
                f26 = (1.0f - (BF32(0x801543CCu) - BF32(rec + 4)) / BF32(0x80394F48u)) * 255.0f;
            else
                f26 = 255.0f;
            if (f26 < 0.0f) f26 = 0.0f;
            alpha = cvt_u32_ido(f26);
            WU32(sp + 0x88, alpha);
            WU8(sp + 0xD3, alpha);
            if (BS16(rec) == 0) reset = 1;
            else if (!(BF32(0x801543CCu) - BF32(rec + 4) < BF32(0x80394F4Cu)) && BU32(rec + 0x18) == 0) reset = 1;
            if (!reset) {
                s32 k;
                for (k = 0; k != 10; k++) {
                    u32 v1 = rec + (u32)(k * 2), s3 = ring;
                    if (BU32(rec + 0x74) == 0) WU16(v1 + 0x34, (u32)BS16(v1 + 0x20));
                    if (BS16(v1 + 0x34) == 0) continue;
                    {
                        s32 s1o = 0;
                        u32 s0 = ring;
                        for (;;) {
                            s32 sk = BS16(s0);
                            s3 = s0;
                            if (k == sk) break;
                            if (sk == 11) {
                                /* free slot: create the icon here */
                                u32 s2 = (u32)(p * 8), buf = sp + 0xAC;
                                s32 a1, nv;
                                ext_800B4360_sprintf(buf, 0x80394AA8u, BU32(0x80393B40u + (u32)(k * 4)));
                                if (BS16(s0 + 2) != -1) {
                                    u32 r = ext_80092E2C(buf, 0, (s8)(BU8(0x80140BDCu) - 1), 1);
                                    ext_80090770(BS16(s0 + 2), r & 0xFFFFu);
                                } else {
                                    u32 r = ext_80092E2C(buf, 0, (s8)(BU8(0x80140BDCu) - 1), 1);
                                    WU16(s0 + 2, ext_8008E398(r, s0 + 4, 0xFFFFFFFFu, 0x42000u));
                                }
                                obj_scale_set(BS16(s0 + 2), 1.5f);
                                WU16(s0, (u32)k);
                                WF32(s0 + 0x44, 0.5f);
                                nv = NVIEW();
                                a1 = nv == 1 ? -0x1C : nv == 2 ? -0x10 : -0xC;
                                WU16(s3 + 0x3C, BU32(0x80115F28u + (u32)(nv * 32) + s2 - 0x20));
                                s1o -= 0x48; s0 -= 0x48;
                                WU16(s3 + 0x3E, BU32(0x80115F28u + (u32)(NVIEW() * 32) + s2 - 0x1C) + (u32)a1);
                                WU16(s3 + 0x40, BU32(0x80393FD0u + (u32)(NVIEW() * 32) + s2 - 0x20));
                                WU16(s3 + 0x42, BU32(0x80393FD0u + (u32)(NVIEW() * 32) + s2 - 0x1C) + (u32)a1);
                                while (s1o >= 0) {
                                    u32 o = s0;
                                    s32 step = NVIEW() == 1 ? 0x12 : 8;
                                    WF32(o + 0x44, 0.5f);
                                    WU16(o + 0x3C, (u32)BS16(o + 0x38));
                                    WU16(o + 0x3E, (u32)BS16(o + 0x3A));
                                    a1 -= step;
                                    s1o -= 0x48;
                                    WU16(o + 0x40, BU32(0x80393FD0u + (u32)(NVIEW() * 32) + s2 - 0x20));
                                    s0 -= 0x48;
                                    WU16(o + 0x42, BU32(0x80393FD0u + (u32)(NVIEW() * 32) + s2 - 0x1C) + (u32)a1);
                                }
                                break;
                            }
                            s1o += 0x48;
                            if (!(s1o < 0x2D0)) break;
                            s0 += 0x48;
                        }
                    }
                    if (BS16(s3 + 2) == -1) continue;
                    {
                        u32 cam = 0x80150B70u + (u32)(p * 0x98);
                        u32 flag = 0x80393B74u + (u32)(p * 4);
                        f32 f2, f0;
                        s32 x0, y0;
                        WF32(s3 + 0x44, BF32(s3 + 0x44) - BF32(0x8002EB94u));
                        f2 = BF32(s3 + 0x44);
                        if (f2 < 0.0f) { WF32(s3 + 0x44, 0.0f); f2 = BF32(s3 + 0x44); }
                        f0 = f2 / 0.5f;
                        x0 = BS16(s3 + 0x40);
                        y0 = BS16(s3 + 0x42);
                        WU16(s3 + 0x38, (u32)trunc_w_n64((f32)(BS16(s3 + 0x3C) - x0) * f0 + (f32)x0));
                        WU16(s3 + 0x3A, (u32)trunc_w_n64((f32)(BS16(s3 + 0x3E) - y0) * f0 + (f32)y0));
                        WU32(sp + 0x10, s3 + 0x28);
                        ext_800A6094(p, s3 + 0x38, cam, 2.0f, s3 + 0x28);
                        ext_8008B32C(cam, s3 + 4, NVIEW() == 2 ? f28 : f24);
                        WF32(s3 + 0x34, f26);
                        WU8(sp + 0xD3, BU32(sp + 0x88));
                        ext_8008E06C_obj_color(BS16(s3 + 2), sp + 0xD0);
                        ext_8008B0D8((u32)BS16(s3 + 2), 0, BU32(flag));
                    }
                }
                np = NPLAYER();
            } else if (BU32(rec + 0x18) == 0) {
                s32 i;
                u32 s0 = ring;
                WU16(rec, 0); WU16(rec + 2, 0);
                WU32(rec + 0x6C, 1);
                WU8(rec + 0x67, 0); WU8(rec + 0x65, 0);
                WU32(rec + 0x10, 0);
                for (i = 0; i != 10; i++, s0 += 0x48) {
                    s32 h;
                    WU16(rec + (u32)(i * 2) + 0x34, 0);
                    h = BS16(s0 + 2);
                    if (h != -1) { ext_80090254(h); WU16(s0 + 2, 0xFFFF); }
                    WU16(s0, 11);
                }
                np = NPLAYER();
            } else {
                np = NPLAYER();
            }
        }
    }
}

/* ------------------------------------------------------------------------
 * 0x8038A408, 1,220 B, hand (game caller 0x80090AF8; frame 0xF8). Scorch
 * mark placement at a0 = position for car a1. Skipped while any of the car's
 * four f32 at +0x5EC..+0x5F8 exceeds 8.0. Four corners (pos + (-6,+3,+6),
 * (-6,+3,-6), (+6,+3,-6), (+6,+3,+6)) at sp+0x98 (stride 12) are each probed
 * with 0x800C4200(corner, sp+0xEC hit, sp+0xC8): on a hit the corner moves
 * to the hit point, y + 0.25. Adjacent corners (0-1, 1-2, 2-3, 3-0) must
 * differ by <= 3.0 in y and <= 200 in squared distance, else no mark. Ring
 * 0x80399A70 (s8 full, u16 next, 25 object handles at +4; reset by
 * 0x8038A8CC): when full the next handle is recycled via 0x8008C874, else a
 * new object 0x800A78BC(4, 0x80394888, u16 0x80399AD8, 0x803948B8, 0x820F,
 * 1) fills it. The four following entries get the fade table 0x803948B8[1..4]
 * and the new mark the corner quad (0x8008C074(h, 0, sp+0x98, 0,
 * 0x803948B8, 0x60F, 0)). Validation: cases 8A408_*.
 * ------------------------------------------------------------------------ */
void b_8038A408_scorch_place(u32 pos, s32 car, u32 sp)
{
    static const u32 pairs[4][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 } };
    u32 c = car_addr(car), s0, ring = 0x80399A70u, ent;
    s32 v1, idx, s1;
    if (8.0f < BF32(c + 0x5EC)) return;
    if (8.0f < BF32(c + 0x5F0)) return;
    if (8.0f < BF32(c + 0x5F4)) return;
    if (8.0f < BF32(c + 0x5F8)) return;
    for (v1 = 0, s0 = sp + 0x98; v1 != 4; v1++, s0 += 0xC) {
        WF32(s0, BF32(pos));
        WF32(s0 + 4, BF32(pos + 4));
        WF32(s0 + 8, BF32(pos + 8));
        WF32(s0 + 4, BF32(s0 + 4) + 3.0f);
        switch (v1) {
        case 0: WF32(s0, BF32(s0) + -6.0f); WF32(s0 + 8, BF32(s0 + 8) + 6.0f); break;
        case 1: WF32(s0, BF32(s0) + -6.0f); WF32(s0 + 8, BF32(s0 + 8) + -6.0f); break;
        case 2: WF32(s0, BF32(s0) + 6.0f); WF32(s0 + 8, BF32(s0 + 8) + -6.0f); break;
        default: WF32(s0, BF32(s0) + 6.0f); WF32(s0 + 8, BF32(s0 + 8) + 6.0f); break;
        }
        WU32(sp + 0x80, (u32)v1);
        if (ext_call4(0x800C4200u, s0, sp + 0xEC, sp + 0xC8, 0) != 0) {
            WF32(s0, BF32(sp + 0xEC));
            WF32(s0 + 8, BF32(sp + 0xF4));
            WF32(s0 + 4, BF32(sp + 0xF0) + 0.25f);
        }
    }
    for (v1 = 0; v1 < 4; v1++) {
        u32 a = sp + 0x98 + pairs[v1][0] * 12, b = sp + 0x98 + pairs[v1][1] * 12;
        f32 dy = BF32(a + 4) - BF32(b + 4), dx = BF32(a) - BF32(b), dz = BF32(a + 8) - BF32(b + 8);
        if (3.0f < fabsf(dy)) return;
        if (v1 == 3) { WF32(sp + 0x90, dy); WF32(sp + 0x8C, dx); WF32(sp + 0x94, dz); }
        if (200.0f < dz * dz + (dx * dx + dy * dy)) return;
    }
    if (BS8(ring) != 0) {
        u32 nx;
        ext_call4(0x8008C874u, BU32(ring + 4 + BU16(ring + 2) * 4u), 0x80394888u, 0, 0);
        idx = BU16(ring + 2);
        nx = (u32)idx + 1;
        WU16(ring + 2, nx);
        WU32(sp + 0x44, (u32)idx);
        if (!((s32)(nx & 0xFFFFu) < 25)) WU16(ring + 2, 0);
        ent = ring + (u32)BS32(sp + 0x44) * 4u;
    } else {
        u32 st[2] = { 0x820Fu, 1 }, h, nx;
        idx = BU16(ring + 2);
        WU32(sp + 0x44, (u32)idx);
        h = ext_callN(0x800A78BCu, 4, 0x80394888u, BU16(0x80399AD8u), 0x803948B8u, 2, st);
        ent = ring + (u32)BS32(sp + 0x44) * 4u;
        WU32(ent + 4, h);
        nx = (u32)BU16(ring + 2) + 1;
        WU16(ring + 2, nx);
        if (!((s32)(nx & 0xFFFFu) < 25)) { WU16(ring + 2, 0); WU8(ring, 1); }
    }
    WU32(sp + 0x38, ent);
    {
        s32 s0i = BS32(sp + 0x44) + 1;
        for (s1 = 1; s1 != 5; s1++, s0i++) {
            s32 k = s0i < 25 ? s0i : s0i - 25;
            u32 h = BU32(ring + 4 + (u32)k * 4u);
            if (h != 0) {
                u32 st[3] = { 0x803948B8u + (u32)s1 * 4u, 0, 0 };
                ext_callN(0x8008C074u, h, 0, 0, 0, 3, st);
            }
        }
    }
    {
        u32 st[3] = { 0x803948B8u, 0x60Fu, 0 };
        ext_callN(0x8008C074u, BU32(ent + 4), 0, sp + 0x98, 0, 3, st);
    }
}

/* ------------------------------------------------------------------------
 * 0x80392894, 1,872 B, hand (HUD script callback at 0x80393DE0; frame 0xB8).
 * Stunt-mode score text, per player p (record 0x80152038 + 0x78p). Nothing
 * while state 0x801174B4 & 0x7C03FFFE. Font 10 (1 viewport) / 12. With a
 * combo running (+0 set, younger than 0x80394F50 s or +0x18 set): for every
 * ring icon (0x803950C0 + 0x2D0p, kind != 11) whose count +0x34+2k and alpha
 * f32 +0x34 are nonzero, 0x800ED66C((f32)(u8)alpha) then "X %i" (0x80394A88)
 * at the icon (+0x38, +0x3A; x + 12 with 1 viewport, else + 6); then the
 * running points +0x10 ("%i" 0x80394A90) right-aligned (0x800B71A0) at the
 * 0x80393FD0 layout. Without a combo and +0x18 clear the record's combo
 * fields are reset. Always: 0x800ED66C(-1.0); a bonus banner while +0x70 > 0
 * — the per-player word 0x80395ED8 + 4p counts it down (-1 -> -2 consumes one
 * +0x70, -2 -> 10 frames), text = language string +0x2D4 ("BONUS"; the ROM
 * passes a callee-clobbered a2 that this format never reads: 0 here) then
 * "%s X %i" with +0x6C at 0x80115F28; +0x70 <= 0 parks the word at -2. If
 * +0x74 == 0: +0x10 = +0xC; else, with +2 clear: the multiplier banner when
 * +0x6C >= 2, the stunt name (+0x67 -> language table 0x8017A4F0 row
 * 0x8017A4EC+0x4C) and the wings bonus (+0x65: 1 -> +0x2CC, 2 -> +0x2D0),
 * each line advanced by 0x800B3F50. Last: the total +0x14 ("%i" 0x80394AA4)
 * at the 0x80393F50 layout. Returns 1. Validation: cases 92894_*.
 * ------------------------------------------------------------------------ */
static void ext_800ED66C(f32 v) { BxArgs a = bx_args0(); a.f12 = f2u(v); bx_ext_invoke(0x800ED66Cu, &a); }
static s32 ext_800B71A0(u32 str, s32 x) { return (s32)ext_call4(0x800B71A0u, str, (u32)(s16)x, 0, 0); }

s32 b_80392894_stunt_hud(u32 a0, u32 sp)
{
    u32 buf = sp + 0x98, rec;
    s32 p;
    WU32(sp + 0xB8, a0);
    if ((BU32(0x801174B4u) & 0x7C03FFFEu) != 0) return 1;
    ext_800B65B4_text_begin(0.0f);
    ext_800B669C(0, 1);
    ext_800B42F0_font_size(NVIEW() == 1 ? 10 : 12);
    if (NPLAYER() > 0) {
        WU32(sp + 0x4C, 0x80395ED8u);
        WU32(sp + 0x50, 0);
        for (p = 0, rec = 0x80152038u; ; ) {
            u32 cnt = BU32(sp + 0x4C), lay = BU32(sp + 0x50);
            s32 s2, s3;
            WU32(sp + 0x94, (u32)p);
            ext_800B74A0_text_color(1);
            if (BS16(rec) != 0 &&
                (BF32(0x801543CCu) - BF32(rec + 4) < BF32(0x80394F50u) || BU32(rec + 0x18) != 0)) {
                u32 s0 = 0x803950C0u + (u32)(p * 0x2D0);
                s32 s1;
                for (s1 = 0; s1 != 0x2D0; s1 += 0x48, s0 += 0x48) {
                    s32 k = BS16(s0), x;
                    f32 a;
                    if (k == 11) continue;
                    if (BS16(rec + 0x34 + (u32)(k * 2)) == 0) continue;
                    a = BF32(s0 + 0x34);
                    if (0.0f == a) continue;
                    ext_800ED66C(cvt_s_u32(cvt_u32_ido(a) & 0xFFu));
                    x = (NVIEW() == 1 ? 12 : 6) + BS16(s0 + 0x38);
                    s3 = BS16(s0 + 0x3A);
                    ext_800B4360_sprintf(buf, 0x80394A88u, (u32)BS16(rec + 0x34 + (u32)(BS16(s0) * 2)));
                    ext_800B71D4_draw_text((s16)x, (s16)s3, buf);
                }
                {
                    s32 nv = NVIEW(), off = nv == 1 ? 12 : 6;
                    u32 row = 0x80393FD0u + (u32)(nv * 32) + lay;
                    s32 x = BS32(row - 0x20);
                    s3 = BS32(row - 0x1C);
                    ext_800B4360_sprintf(buf, 0x80394A90u, BU32(rec + 0x10));
                    x = ext_800B71A0(buf, (s16)(off + x));
                    ext_800B71D4_draw_text((s16)x, (s16)s3, buf);
                }
            } else if (BU32(rec + 0x18) == 0) {
                s32 i;
                WU16(rec, 0); WU16(rec + 2, 0);
                WU32(rec + 0x6C, 1);
                WU8(rec + 0x65, 0); WU8(rec + 0x67, 0);
                WU32(rec + 0x10, 0);
                for (i = 0; i < 10; i++) WU16(rec + 0x34 + (u32)(i * 2), 0);
            }
            ext_800ED66C(-1.0f);
            {
                s32 v1 = BS32(rec + 0x70);
                if (v1 <= 0) {
                    WU32(cnt, 0xFFFFFFFEu);
                } else {
                    s32 v0 = BS32(cnt);
                    if (v0 == -1) { v0 = -2; WU32(rec + 0x70, (u32)(v1 - 1)); WU32(cnt, (u32)v0); }
                    else if (v0 == -2) { WU32(cnt, 10); v0 = 10; }
                    if (v0 >= 0) {
                        u32 row = 0x80115F28u + (u32)(NVIEW() * 32) + lay;
                        s32 x = BS32(row - 0x20), y = BS32(row - 0x1C);
                        ext_800B4360_sprintf(buf, BU32(BU32(0x8017A4E4u) + 0x2D4), 0);
                        ext_call4(0x800B4360u, buf, 0x80394A94u, buf, BU32(rec + 0x6C));
                        x = ext_800B71A0(buf, (s16)x);
                        ext_800B71D4_draw_text((s16)x, (s16)y, buf);
                        WU32(cnt, BU32(cnt) - 1);
                    }
                }
            }
            if (BU32(rec + 0x74) == 0) {
                WU32(rec + 0x10, BU32(rec + 0xC));
            } else if (BS16(rec + 2) == 0) {
                u32 row = 0x80115F28u + (u32)(NVIEW() * 32) + lay;
                s32 n6c = BS32(rec + 0x6C), v;
                s2 = BS32(row - 0x20);
                s3 = BS32(row - 0x1C);
                if (!(n6c < 2)) {
                    s32 x;
                    ext_800B4360_sprintf(buf, BU32(BU32(0x8017A4E4u) + 0x2D4), 0);
                    ext_call4(0x800B4360u, buf, 0x80394A9Cu, buf, BU32(rec + 0x6C));
                    x = ext_800B71A0(buf, (s16)s2);
                    ext_800B71D4_draw_text((s16)x, (s16)s3, buf);
                    s3 += ext_800B3F50_line_height();
                }
                v = BS8(rec + 0x67);
                if (v != 0) {
                    u32 t = BU32(0x8017A4F0u) + BU16(BU32(0x8017A4ECu) + 0x4C) * 4u;
                    s32 x = ext_800B71A0(BU32(t + (u32)(v * 4) - 0xC), (s16)s2);
                    t = BU32(0x8017A4F0u) + BU16(BU32(0x8017A4ECu) + 0x4C) * 4u;
                    ext_800B71D4_draw_text((s16)x, (s16)s3, BU32(t + (u32)(BS8(rec + 0x67) * 4) - 0xC));
                    s3 += ext_800B3F50_line_height();
                }
                v = BS8(rec + 0x65);
                if (v == 1 || v == 2) {
                    u32 off = v == 1 ? 0x2CC : 0x2D0;
                    s32 x = ext_800B71A0(BU32(BU32(0x8017A4E4u) + off), (s16)s2);
                    ext_800B71D4_draw_text((s16)x, (s16)s3, BU32(BU32(0x8017A4E4u) + off));
                }
            }
            ext_800B74A0_text_color(1);
            {
                u32 row = 0x80393F50u + (u32)(NVIEW() * 32) + lay;
                s32 x;
                s2 = BS32(row - 0x20);
                s3 = BS32(row - 0x1C);
                ext_800B4360_sprintf(buf, 0x80394AA4u, BU32(rec + 0x14));
                x = ext_800B71A0(buf, (s16)s2);
                ext_800B71D4_draw_text((s16)x, (s16)s3, buf);
            }
            p++;
            WU32(sp + 0x4C, cnt + 4);
            WU32(sp + 0x50, lay + 8);
            WU32(sp + 0x94, (u32)p);
            rec += 0x78;
            if (!(p < NPLAYER())) break;
        }
    }
    ext_800B669C(0, 3);
    ext_800B65B4_text_begin(-1.0f);
    return 1;
}

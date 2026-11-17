/*
 * battle_hud3 — per-player weapon HUD callback.
 *
 * b_8038AA8C_player_hud is installed by hud_attach in each player's HUD record. Per frame
 * it keeps the player's lock-on markers and weapon icon in step with the weapon the player
 * holds: it releases them when the weapon changes or the car is dead, builds them for the
 * weapon's kind, pulses the icon scale with a random component, places the lock-on
 * markers in each viewport and offsets the icon to the car model's mount point (table at
 * 0x803943A4). `sp` is the N64 address of the ROM frame (0x88 bytes): the words the ROM
 * passes by address or reads without writing live there. Float constants come from image-B
 * data; only the lui immediates of the code appear as literals.
 *
 * ROM: 0x8038AA8C (7812 bytes)  b_8038AA8C_player_hud
 */
#include "battle.h"
#include "bx_ext.h"

/* lock-on marker records (image-B BSS) */
#define LOCK0      0x80399550u   /* kind-0 weapon: 0x148 B per player */
#define LOCK0_SZ   0x148u
#define LOCK1      0x80399120u   /* kind-1 weapon: 0x10C B per player (0x8038AA14 releases it) */
#define LOCK1_SZ   0x10Cu
#define HUD_STATE  0x80399118u   /* s8 per player: weapon kind the markers were built for */
#define MOUNT_TAB  0x803943A4u   /* f32[3] per (weapon * 0x9C + car model * 12) */
#define FRAME_DT   0x8002EB94u   /* f32 frame time */

static u32 frame_addr3(u32 id) { return BU32(0x80151AE8u + (id >> 10) * 8u) + (id & 0x3FFu) * 36u; }
static u32 ext_8008B3A0(s32 h) { return ext_call4(0x8008B3A0u, (u32)h, 0, 0, 0); }

/* marker matrix := car matrix m (0x8008D6B0), position := m.T + o.x*row0 +
 * o.y*row1 + o.z*row2, accumulated in the ROM's order through memory. */
static void place_marker(u32 m, u32 mtx, u32 pos, f32 ox, f32 oy, f32 oz)
{
    ext_8008D6B0_mtx_copy(m, mtx);
    WF32(pos + 0, ox * BF32(m + 0x00) + BF32(m + 0x24));
    WF32(pos + 4, ox * BF32(m + 0x04) + BF32(m + 0x28));
    WF32(pos + 8, ox * BF32(m + 0x08) + BF32(m + 0x2C));
    WF32(pos + 0, oy * BF32(m + 0x0C) + BF32(pos + 0));
    WF32(pos + 4, oy * BF32(m + 0x10) + BF32(pos + 4));
    WF32(pos + 8, oy * BF32(m + 0x14) + BF32(pos + 8));
    WF32(pos + 0, oz * BF32(m + 0x18) + BF32(pos + 0));
    WF32(pos + 4, oz * BF32(m + 0x1C) + BF32(pos + 4));
    WF32(pos + 8, oz * BF32(m + 0x20) + BF32(pos + 8));
}

/* show handle h in the player's viewport mask (pl+0x35C viewport, +0x35D) */
static void show_in_view(u32 pl, u32 h)
{
    s32 v;
    ext_8008B0D8(h, 0, 0xF);
    v = BS8(pl + 0x35C);
    if (v >= 0 && BS8(pl + 0x35D) < 2) ext_8008AE8C(h, 1, 1u << (v & 31));
}

/* ------------------------------------------------------------------------
 * 0x8038AA8C, 7,812 B, hand. Per-player weapon HUD callback, installed by
 * 0x8038C910 in the player's HUD record (a0 = player + 0x2F0; +6 s16 HUD
 * object, +8 s16 player). Dispatchers 0x800B047C / 0x800B08A4 pass a1 = 1,
 * 0x800B1FB0 passes 0; all three ignore v0 (void here).
 * a1 == 0, or the car dead (car +0x640): markers released (state 1 ->
 * 0x8038AA14, state 0 -> 0x8038A95C), weapon 8 / ammo -1, object hidden
 * (0x8008AE8C(h, 0, 15)).
 * Otherwise: object colour = pl +0x34C (alpha raised to >= 0x30 when
 * pl +0x38C bit 0), car matrix = 0x8008B3A0(object 0x80139322[p*64]);
 * weapon 8 hides the object, else it is shown in the player's viewport.
 * Weapon changed (vs 0x80399118[p]): old markers released, state = weapon;
 * weapon 0 builds the 5 + 1 kind-0 markers (res 0x80399B40[0..4] /
 * 0x80399B58, colour 0x80394884, 1.5 + rand(1.5) pulse scale), weapon 1 the
 * 5 kind-1 markers (colour FF FF 2B), weapons 0..7 pick HUD icon
 * 0xD8 + kind (weapon >= 9: the ROM's uninitialised sp+0x80), set by
 * 0x80090770(0x8013933A[p*64], 0x801427C0[icon]) and offset to the mount
 * 0x803943A4 + 0x9C*w + 12*model (0x8008D6FC); weapon 8 returns.
 * Every frame: markers follow the car (mount + per-kind offset, 0x80394D5C..
 * / 0x80394D74..). State 1: flash timer (+0x104/+0x108, 1/30 s), from
 * pl +0x3A0 >= 5 two random markers (rand 4 + 1 and the next, wrapping to
 * 1) are rotated (0x8009EA68) and scaled (0x8008B32C, 0.85 + rand .75) and
 * shown. State 0: ring animation (+0x138 step, +0x139 frame 0x80399B08[],
 * +0x140 timer 1/30 s; +0x13A/+0x144 1/15 s flash), from pl +0x3A0 >= 5 a
 * restart with four rotated / scaled markers; last, the ring scale +0x13C.
 * Validation: cases AA8C_*.
 * ------------------------------------------------------------------------ */
void b_8038AA8C_player_hud(u32 rec, s32 alive, u32 sp)
{
#define P() ((s32)BS16(rec + 8))
    u32 pl = player_addr(BS16(rec + 8));
    u32 m;
    s32 w, st, i;
    f32 ox, oy, oz;
    WU32(sp + 0x6C, BU32(0x80394884u));
    if ((s16)alive == 0 || BS8(car_addr(P()) + CAR_DEAD) != 0) {
        s32 p = P();
        st = BS8(HUD_STATE + (u32)p);
        if (st == 1) b_8038AA14_lock_release(p);
        else if (st == 0) b_8038A95C_hud_release(p);
        WU8(pl + PL_WEAPON, 8);
        WU8(pl + PL_AMMO, 0xFF);
        ext_8008AE8C((u32)(s32)BS16(rec + 6), 0, 0xF);
        return;
    }
    WU32(sp + 0x70, BU32(pl + 0x34C));
    if (BU32(pl + 0x38C) & 1u) {
        u32 a = BU8(pl + 0x3A1);
        WU8(sp + 0x73, a);
        if (a < 0x30) WU8(sp + 0x73, 0x30);
    }
    ext_8008E06C_obj_color(BS16(0x8013933Au + (u32)(P() * 64)), sp + 0x70);
    m = ext_8008B3A0(BS16(0x80139322u + (u32)(P() * 64)));
    if (BS8(pl + PL_WEAPON) == 8)
        ext_8008AE8C((u32)(s32)BS16(rec + 6), 1, 0xF);
    else if (BS8(pl + 0x35C) >= 0 && BS8(pl + 0x35D) < 2) {
        ext_8008B0D8((u32)(s32)BS16(rec + 6), 0, 0xF);
        ext_8008AE8C((u32)(s32)BS16(rec + 6), 1, 1u << (BS8(pl + 0x35C) & 31));
    } else
        ext_8008B0D8((u32)(s32)BS16(rec + 6), 0, 0xF);

    w = BS8(pl + PL_WEAPON);
    if (w != BS8(HUD_STATE + (u32)P())) {
        u32 mt = MOUNT_TAB + (u32)(w * 0x9C) + BU8(car_addr(P()) + 8) * 12u;
        s32 p;
        ox = BF32(mt); oy = BF32(mt + 4); oz = BF32(mt + 8);
        p = P();
        st = BS8(HUD_STATE + (u32)p);
        if (st == 1) b_8038AA14_lock_release(p);
        else if (st == 0) b_8038A95C_hud_release(p);
        WU8(HUD_STATE + (u32)P(), BU8(pl + PL_WEAPON));
        switch (BU8(pl + PL_WEAPON)) {
        case 0:
            ox += BF32(0x80394D44u); oy += BF32(0x80394D48u); oz += BF32(0x80394D4Cu);
            WU32(sp + 0x80, 0xD8);
            for (i = 0; i < 5; i++) {
                u32 r = LOCK0 + (u32)P() * LOCK0_SZ, h;
                place_marker(m, r + 0x14 + 0x30u * (u32)i, r + 0x38 + 0x30u * (u32)i, ox, oy, oz);
                r = LOCK0 + (u32)P() * LOCK0_SZ;
                h = ext_8008E398(BU32(0x80399B40u + 4u * (u32)i), r + 0x14 + 0x30u * (u32)i, 0xFFFFFFFFu, 0x42000u);
                WU32(LOCK0 + (u32)P() * LOCK0_SZ + 4u * (u32)i, h);
                ext_8008E06C_obj_color(BS16(LOCK0 + (u32)P() * LOCK0_SZ + 4u * (u32)i + 2), sp + 0x6C);
                ext_8008AE8C(BU32(LOCK0 + (u32)P() * LOCK0_SZ + 4u * (u32)i), 1, 0xF);
            }
            {
                u32 r = LOCK0 + (u32)P() * LOCK0_SZ, h;
                place_marker(m, r + 0x108, r + 0x12C, ox, oy, oz);
                h = ext_8008E398(BU32(0x80399B58u), LOCK0 + (u32)P() * LOCK0_SZ + 0x108, 0xFFFFFFFFu, 0x42000u);
                WU32(LOCK0 + (u32)P() * LOCK0_SZ + 0x104, h);
                ext_8008E06C_obj_color(BS16(LOCK0 + (u32)P() * LOCK0_SZ + 0x106), sp + 0x6C);
                ext_8008AE8C(BU32(LOCK0 + (u32)P() * LOCK0_SZ + 0x104), 1, 0xF);
                WU8(LOCK0 + (u32)P() * LOCK0_SZ + 0x138, 0xFF);
                WF32(LOCK0 + (u32)P() * LOCK0_SZ + 0x140, 0.0f);
                {
                    f32 rr = ext_8008B2E4(1.5f);
                    WF32(LOCK0 + (u32)P() * LOCK0_SZ + 0x13C, rr + 1.5f);
                }
            }
            break;
        case 1:
            ox += BF32(0x80394D50u); oy += BF32(0x80394D54u); oz += BF32(0x80394D58u);
            WU32(sp + 0x80, 0xD9);
            for (i = 0; i < 5; i++) {
                u32 r = LOCK1 + (u32)P() * LOCK1_SZ, h;
                place_marker(m, r + 0x14 + 0x30u * (u32)i, r + 0x38 + 0x30u * (u32)i, ox, oy, oz);
                WU8(sp + 0x6C, 0xFF); WU8(sp + 0x6D, 0xFF); WU8(sp + 0x6E, 0x2B);
                h = ext_8008E398(BU32(0x80399B40u + 4u * (u32)i),
                                 LOCK1 + (u32)P() * LOCK1_SZ + 0x14 + 0x30u * (u32)i, 0xFFFFFFFFu, 0x42000u);
                WU32(LOCK1 + (u32)P() * LOCK1_SZ + 4u * (u32)i, h);
                ext_8008E06C_obj_color(BS16(LOCK1 + (u32)P() * LOCK1_SZ + 4u * (u32)i + 2), sp + 0x6C);
                ext_8008AE8C(BU32(LOCK1 + (u32)P() * LOCK1_SZ + 4u * (u32)i), 1, 0xF);
            }
            break;
        case 2: WU32(sp + 0x80, 0xDA); break;
        case 3: WU32(sp + 0x80, 0xDB); break;
        case 4: WU32(sp + 0x80, 0xDC); break;
        case 5: WU32(sp + 0x80, 0xDD); break;
        case 6: WU32(sp + 0x80, 0xDE); break;
        case 7: WU32(sp + 0x80, 0xDF); break;
        case 8: return;
        default: break;   /* >= 9: icon id = whatever sp+0x80 holds */
        }
        ext_80090770(BS16(0x8013933Au + (u32)(P() * 64)), BU16(0x801427C0u + BU32(sp + 0x80) * 2u));
        ext_8008D6FC(BS16(0x8013933Au + (u32)(P() * 64)),
                     MOUNT_TAB + (u32)(BS8(pl + PL_WEAPON) * 0x9C) + BU8(car_addr(P()) + 8) * 12u, 0);
    }

    /* ---- every frame: markers follow the car ---- */
    w = BS8(pl + PL_WEAPON);
    {
        u32 mt = MOUNT_TAB + (u32)(w * 0x9C) + BU8(car_addr(P()) + 8) * 12u;
        ox = BF32(mt); oy = BF32(mt + 4); oz = BF32(mt + 8);
    }
    if (BS8(HUD_STATE + (u32)P()) == 1) {
        u32 r;
        ox += BF32(0x80394D5Cu); oy += BF32(0x80394D60u); oz += BF32(0x80394D64u);
        for (i = 0; i < 5; i++) {
            r = LOCK1 + (u32)P() * LOCK1_SZ;
            place_marker(m, r + 0x14 + 0x30u * (u32)i, r + 0x38 + 0x30u * (u32)i, ox, oy, oz);
        }
        r = LOCK1 + (u32)P() * LOCK1_SZ;
        if (BU32(r + 0x104) != 0) {
            WF32(r + 0x108, BF32(r + 0x108) + BF32(FRAME_DT));
            r = LOCK1 + (u32)P() * LOCK1_SZ;
            if (BF32(0x80394D68u) <= BF32(r + 0x108)) {
                WU32(r + 0x104, 0);
                for (i = 0; i < 5; i++)
                    ext_8008AE8C(BU32(LOCK1 + (u32)P() * LOCK1_SZ + 4u * (u32)i), 1, 0xF);
            }
        }
        if (BS8(pl + PL_3A0) >= 5) {
            s32 idx, s0, s1;
            f32 ang, sc;
            WU32(LOCK1 + (u32)P() * LOCK1_SZ + 0x104, 1);
            WF32(LOCK1 + (u32)P() * LOCK1_SZ + 0x108, 0.0f);
            show_in_view(pl, BU32(LOCK1 + (u32)P() * LOCK1_SZ));
            idx = trunc_w(ext_8008B2E4(4.0f)) + 1;
            ang = ext_8008B2E4(0.5f);
            s0 = idx * 0x30; s1 = idx * 4;
            ext_8009EA68_rot(ang, LOCK1 + (u32)P() * LOCK1_SZ + (u32)s0 + 0x14);
            sc = ext_8008B2E4(0.75f) + BF32(0x80394D6Cu);
            r = LOCK1 + (u32)P() * LOCK1_SZ + (u32)s0 + 0x14;
            ext_8008B32C(r, r, sc);
            show_in_view(pl, BU32(LOCK1 + (u32)P() * LOCK1_SZ + (u32)s1));
            s1 += 4; s0 += 0x30;
            if (!(s1 < 0x14)) { s0 = 0x30; s1 = 4; }
            ext_8009EA68_rot(ang, LOCK1 + (u32)P() * LOCK1_SZ + (u32)s0 + 0x14);
            sc = ext_8008B2E4(0.75f) + BF32(0x80394D70u);
            r = LOCK1 + (u32)P() * LOCK1_SZ + (u32)s0 + 0x14;
            ext_8008B32C(r, r, sc);
            show_in_view(pl, BU32(LOCK1 + (u32)P() * LOCK1_SZ + (u32)s1));
        }
    }
    if (BS8(HUD_STATE + (u32)P()) != 0) return;

    /* ---- state 0: ring markers ---- */
    {
        u32 r;
        ox += BF32(0x80394D74u); oy += BF32(0x80394D78u); oz += BF32(0x80394D7Cu);
        for (i = 0; i < 5; i++) {
            r = LOCK0 + (u32)P() * LOCK0_SZ;
            place_marker(m, r + 0x14 + 0x30u * (u32)i, r + 0x38 + 0x30u * (u32)i, ox, oy, oz);
        }
        r = LOCK0 + (u32)P() * LOCK0_SZ;
        place_marker(m, r + 0x108, r + 0x12C, ox, oy, oz);
        r = LOCK0 + (u32)P() * LOCK0_SZ;
        if (BS8(r + 0x138) != -1) {
            WF32(r + 0x140, BF32(r + 0x140) - BF32(FRAME_DT));
            r = LOCK0 + (u32)P() * LOCK0_SZ;
            if (BF32(r + 0x140) <= 0.0f) {
                WF32(r + 0x140, BF32(0x80394D80u));
                r = LOCK0 + (u32)P() * LOCK0_SZ;
                WU8(r + 0x138, (u32)(BS8(r + 0x138) + 1));
                r = LOCK0 + (u32)P() * LOCK0_SZ;
                if (BS8(r + 0x138) >= 5) {
                    ext_8008AE8C(BU32(r + 0x104), 1, 0xF);
                    WU8(LOCK0 + (u32)P() * LOCK0_SZ + 0x138, 0xFF);
                } else {
                    s32 f;
                    WU8(r + 0x139, (u32)(BS8(r + 0x139) + 1));
                    r = LOCK0 + (u32)P() * LOCK0_SZ;
                    f = BS8(r + 0x139);
                    if (f >= 5) {
                        WU8(r + 0x139, 0);
                        r = LOCK0 + (u32)P() * LOCK0_SZ;
                        f = BS8(r + 0x139);
                    }
                    ext_8008D870(BS16(r + 0x106), frame_addr3(BU16(0x80399B08u + (u32)(f * 2))), -1);
                }
            }
        }
        r = LOCK0 + (u32)P() * LOCK0_SZ;
        if (BS16(r + 0x13A) != 0) {
            WF32(r + 0x144, BF32(r + 0x144) + BF32(FRAME_DT));
            r = LOCK0 + (u32)P() * LOCK0_SZ;
            if (BF32(0x80394D84u) <= BF32(r + 0x144)) {
                WU16(r + 0x13A, 0);
                for (i = 0; i < 5; i++)
                    ext_8008AE8C(BU32(LOCK0 + (u32)P() * LOCK0_SZ + 4u * (u32)i), 1, 0xF);
            }
        }
        if (BS8(pl + PL_3A0) >= 5) {
            f32 rr;
            rr = ext_8008B2E4(1.5f);
            WF32(LOCK0 + (u32)P() * LOCK0_SZ + 0x13C, rr + 1.5f);
            WF32(LOCK0 + (u32)P() * LOCK0_SZ + 0x140, BF32(0x80394D88u));
            WU8(LOCK0 + (u32)P() * LOCK0_SZ + 0x138, 0);
            rr = ext_8008B2E4(5.0f);
            WU8(LOCK0 + (u32)P() * LOCK0_SZ + 0x139, (u32)trunc_w(rr));
            ext_8008D870(BS16(LOCK0 + (u32)P() * LOCK0_SZ + 0x106), frame_addr3(BU16(0x80399B08u)), -1);
            show_in_view(pl, BU32(LOCK0 + (u32)P() * LOCK0_SZ + 0x104));
            WU16(LOCK0 + (u32)P() * LOCK0_SZ + 0x13A, 1);
            WF32(LOCK0 + (u32)P() * LOCK0_SZ + 0x144, 0.0f);
            show_in_view(pl, BU32(LOCK0 + (u32)P() * LOCK0_SZ));
            for (i = 1; i < 5; i++) {
                f32 a = ext_8008B2E4(1.25f), sc;
                ext_8009EA68_rot(a - 0.5f, LOCK0 + (u32)P() * LOCK0_SZ + 0x30u * (u32)i + 0x14);
                sc = ext_8008B2E4(0.25f) + BF32(0x80394D8Cu);
                r = LOCK0 + (u32)P() * LOCK0_SZ + 0x30u * (u32)i + 0x14;
                ext_8008B32C(r, r, sc);
                show_in_view(pl, BU32(LOCK0 + (u32)P() * LOCK0_SZ + 4u * (u32)i));
            }
        }
        r = LOCK0 + (u32)P() * LOCK0_SZ + 0x108;
        ext_call4(0x8008B32Cu, r, r, BU32(LOCK0 + (u32)P() * LOCK0_SZ + 0x13C), 0);
    }
#undef P
}

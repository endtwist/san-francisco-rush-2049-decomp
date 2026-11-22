/*
 * battle_update — per-frame weapon projectile update and the battle-mode frame update.
 *
 * b_8038E114_weapons_update walks the active projectile list (records of 0x68 bytes) once
 * per battle frame: held mines follow the owner's launch point; lifetimes count down and
 * expired records release their objects; each kind moves its own way (kinds 0 to 7:
 * straight shots at 1000 or 2000 units/s, a lob, a mine with drag, homing, thrust, the
 * expanding ring); a sweep test against cars and a world ray cast then bounce, explode
 * (900-unit radial damage) or leave a wall decal; objects are placed by kind. Damage per
 * kind: 400, 114, 800, 960, 960, -, 520, 66, other 80. b_8038FCE0_battle_frame is the
 * battle-mode (game mode 6) frame update: it moves shell casings, then for each player
 * runs the status effects, auto-aim, weapon drop, refire timer and firing (creating
 * projectile records; mines are armed instead), clears the decal list and runs the
 * projectile update and the smoke trail pass. A private helper restores a car's top-speed
 * statistics when a boost weapon is dropped.
 *
 * ROM: 0x8038E114 (5196 bytes)  b_8038E114_weapons_update
 * ROM: 0x8038FCE0 (3056 bytes)  b_8038FCE0_battle_frame
 */
#include "battle.h"
#include "bx_ext.h"
#include <math.h>

#ifndef FRAME_DT
#define FRAME_DT  0x8002EB94u
#endif
#define GRAVITY   0x80142764u

#ifndef BX_DT_DEFINED
#define BX_DT_DEFINED
static inline f32 dt(void) { return BF32(FRAME_DT); }
#endif

static void free_record(u32 rec) { ext_800AFA84_pool_free(WREC_POOL, rec); }

/* colour word for the mine objects: owner +0x34C, alpha = max(+0x3A1, 0x30)
 * while armoured (+0x38C bit 0). */
static void owner_colour(u32 col, u32 pl)
{
    WU32(col, BU32(pl + 0x34C));
    if (BU32(pl + PL_FLAGS) & 1u) {
        u32 a = BU8(pl + 0x3A1);
        WU8(col + 3, a < 0x30 ? 0x30 : a);
    }
}

static int held_mine_ok(u32 pl, u32 car)
{
    return BS8(pl + PL_WEAPON) == 3 && BS8(car + CAR_DEAD) == 0 &&
           BS8(pl + PL_ACTIVE) != 0 && BS8(pl + PL_EXCLUDED) == 0;
}

/* Explosion: radial damage around the impact + effect (kinds 2/4/6). */
static void explode(u32 rec, u32 endpoint, s32 magnitude)
{
    b_8038D798_radial_damage(rec + 0x20, endpoint, BS8(rec + 4), 900.0f, magnitude);
    ext_800AF06C(rec + 0x20, 0, 0.5f, 1);
}

/* HIT_WALL decal: quad of +/-(row0*k) +/-(row1*k) around the position. */
static void wall_decal(u32 rec, f32 k)
{
    u32 v = bx_scratch_alloc(48), node, h;
    f32 ax = BF32(rec + 0x38) * k, ay = BF32(rec + 0x3C) * k, az = BF32(rec + 0x40) * k;
    f32 bx = BF32(rec + 0x44) * k, by = BF32(rec + 0x48) * k, bz = BF32(rec + 0x4C) * k;
    f32 px = BF32(rec + 0x20), py = BF32(rec + 0x24), pz = BF32(rec + 0x28);
    WF32(rec + 8, FC(0x33D6BF95));
    WF32(v + 0x00, (px - ax) - bx); WF32(v + 0x04, (py - ay) - by); WF32(v + 0x08, (pz - az) - bz);
    WF32(v + 0x0C, (ax + px) - bx); WF32(v + 0x10, (ay + py) - by); WF32(v + 0x14, (az + pz) - bz);
    WF32(v + 0x18, bx + (ax + px)); WF32(v + 0x1C, by + (ay + py)); WF32(v + 0x20, bz + (az + pz));
    WF32(v + 0x24, bx + (px - ax)); WF32(v + 0x28, by + (py - ay)); WF32(v + 0x2C, bz + (pz - az));
    if (BU16(0x80394F88u) == 0)
        ext_800B24EC(0x80394D08u /* "HIT_WALL" */, 0x80394F88u, 0, (s8)(BU8(0x80140BDCu) - 1), 1);
    node = ext_8008E3C0_pool_alloc(0x8039A5F8u);
    h = ext_800A78BC(4, v, BU16(0x80394F88u), 0x803942E8u, 0x20F, 1);
    WU32(node + 4, h);
    if (h == 0) ext_800AFA84_pool_free(0x8039A5F8u, node);
}

/* surface bounce: v' = M^-1 * (Mv with y := f(y)) using the raycast frame */
static void bounce(u32 rec, u32 frame, int mode, f32 k)
{
    u32 loc = bx_scratch_alloc(12);
    ext_800A61B0(rec + 0x14, loc, frame);
    if (mode == 0) WF32(loc + 4, -BF32(loc + 4) * k);
    else WF32(loc + 4, k);
    ext_8009E820(loc, rec + 0x14, frame);
}

void b_8038E114_weapons_update(void)
{
    u32 rec = BU32(WREC_ACTIVE_HEAD);
    f32 f22 = 0.0f;   /* ROM: per-kind decal size; carried in a stack spill */

    while (rec != 0) {
        u32 next = BU32(rec);
        u32 pl, car;
        f32 px, py, pz, f20;
        s32 mag = 0;
        u32 hit, kind;
        int wall;
        u32 frame = bx_scratch_alloc(64);   /* raycast output frame (sp+0x80) */
        u32 prevp = bx_scratch_alloc(12);   /* previous position (sp+0xF4) */

        /* ---------------- 1. held mine ---------------- */
        if (BS8(rec + 6) == 3 && 0.0f == BF32(rec + 0xC)) {
            u32 tab, wtab = 0x80394B08u, model;
            f32 ox, oy, oz;
            pl = player_addr(BS8(rec + 4));
            car = car_addr(BS8(rec + 4));
            WF32(rec + 0x20, BF32(pl + 8));
            WF32(rec + 0x24, BF32(pl + 12));
            WF32(rec + 0x28, BF32(pl + 16));
            tab = 0x803943A4u;
            model = BU8(car + 8);
            ox = BF32(tab + model * 12u + 0x1D4) + BF32(wtab + 0x24);
            oy = BF32(tab + BU8(car + 8) * 12u + 0x1D8) + BF32(wtab + 0x28);
            oz = BF32(tab + BU8(car + 8) * 12u + 0x1DC) + BF32(wtab + 0x2C);
            WF32(rec + 0x20, oz * BF32(pl + 0x44) + BF32(rec + 0x20));
            WF32(rec + 0x24, oz * BF32(pl + 0x48) + BF32(rec + 0x24));
            WF32(rec + 0x28, oz * BF32(pl + 0x4C) + BF32(rec + 0x28));
            WF32(rec + 0x20, oy * BF32(pl + 0x38) + BF32(rec + 0x20));
            WF32(rec + 0x24, oy * BF32(pl + 0x3C) + BF32(rec + 0x24));
            WF32(rec + 0x28, oy * BF32(pl + 0x40) + BF32(rec + 0x28));
            WF32(rec + 0x20, ox * BF32(pl + 0x2C) + BF32(rec + 0x20));
            WF32(rec + 0x24, ox * BF32(pl + 0x30) + BF32(rec + 0x24));
            WF32(rec + 0x28, ox * BF32(pl + 0x34) + BF32(rec + 0x28));
            ext_8008D6B0_mtx_copy(pl + PL_MTX, rec + 0x38);
            ext_80090F44_rot(BF32(0x80394E1Cu), rec + 0x38);
            if (BU32(pl + PL_3A4) == 1) {
                if (!held_mine_ok(pl, car)) {
                    WU32(pl + PL_3A4, 0);
                    free_record(rec);
                    rec = next;
                    continue;
                }
                WU32(pl + PL_3A4, 2);
                if (BU32(rec + WR_OBJ_A) == 0) {
                    u32 col = bx_scratch_alloc(4), b;
                    s32 team;
                    u32 tv;
                    owner_colour(col, pl);
                    WU32(rec + WR_OBJ_A, b_8038D328_fx_create(4, 0xFFFFFFFFu, 0x2000, 0));
                    ext_8008E06C_obj_color(BS16(BU32(rec + WR_OBJ_A) + 6), col);
                    b = b_8038D328_fx_create(5, BU32(BU32(rec + WR_OBJ_A) + 4), 0x2080, 1);
                    WU32(rec + WR_OBJ_B, b);
                    ext_8008E06C_obj_color(BS16(b + 6), col);
                    team = BS8(CAR_TEAM_TABLE + (u32)BS8(rec + 4));
                    tv = BU16(0x80399AF8u + (u32)team * 2u);
                    ext_8008D870(BS16(b + 6),
                                 (tv & 0x3FFu) * 36u + BU32(0x80151AE8u + (tv >> 10) * 8u), -1);
                }
                WF32(rec + 0x10, 0.0f);
            }
            if (BU32(pl + PL_3A4) == 2) {
                u32 in, col;
                if (!held_mine_ok(pl, car)) {
                    WU32(pl + PL_3A4, 0);
                    b_8038E088_wrec_release_fx(rec);
                    free_record(rec);
                    rec = next;
                    continue;
                }
                {
                    u32 o = BU32(rec + WR_OBJ_A);
                    WF32(o + 0x2C, BF32(rec + 0x20));
                    WF32(o + 0x30, BF32(rec + 0x24));
                    WF32(o + 0x34, BF32(rec + 0x28));
                    ext_8008D6B0_mtx_copy(rec + 0x38, o + 8);
                }
                col = bx_scratch_alloc(4);
                owner_colour(col, pl);
                ext_8008E06C_obj_color(BS16(BU32(rec + WR_OBJ_A) + 6), col);
                ext_8008E06C_obj_color(BS16(BU32(rec + WR_OBJ_B) + 6), col);
                in = BU32(pl + PL_INPUT);
                if (in != 0 && (BU32(in + 0x3C) & BU32(in + 4)) != 0) {
                    s32 am;
                    WU8(col + 3, 0xFF);
                    ext_8008E06C_obj_color(BS16(BU32(rec + WR_OBJ_A) + 6), col);
                    ext_8008E06C_obj_color(BS16(BU32(rec + WR_OBJ_B) + 6), col);
                    am = BS8(pl + PL_AMMO);
                    if (am > 0) WU8(pl + PL_AMMO, (u32)(am - 1));
                    WU8(pl + PL_3A0, 6);
                    ext_800B61A8_sound(BU32(0x803942CCu), BS8(rec + 4), 1, 1);
                    WF32(pl + 0x3AC, 1.0f);
                    WF32(rec + 0x14, BF32(rec + 0x44) * 15.0f + BF32(pl + 0x14));
                    WF32(rec + 0x18, BF32(rec + 0x48) * 15.0f + BF32(pl + 0x18));
                    WF32(rec + 0x1C, BF32(rec + 0x4C) * 15.0f + BF32(pl + 0x1C));
                    WU32(pl + PL_3A4, 0);
                    WF32(rec + 8, 5.0f);
                } else {
                    u32 o = BU32(rec + WR_OBJ_A);
                    ext_8008B32C(o + 8, o + 8, 0.5f);
                    rec = next;
                    continue;
                }
            }
        }

        /* ---------------- 2. lifetime ---------------- */
        WF32(rec + 8, BF32(rec + 8) - dt());
        WF32(rec + 0xC, BF32(rec + 0xC) + dt());
        if (BF32(rec + 8) <= 0.0f) {
            b_8038E088_wrec_release_fx(rec);
            free_record(rec);
            rec = next;
            continue;
        }

        /* ---------------- 3. motion ---------------- */
        px = BF32(rec + 0x20); py = BF32(rec + 0x24); pz = BF32(rec + 0x28);
        WF32(prevp, px); WF32(prevp + 4, py); WF32(prevp + 8, pz);
        pl = player_addr(BS8(rec + 4));
        kind = BU8(rec + 6);
        f20 = BF32(rec + 0x10);
        {
            int fwd = 0;          /* displacement along forward row +0x50 */
            f32 step = 0.0f;
            switch (kind) {
            case 3: {
                f32 vy = BF32(rec + 0x18) - BF32(GRAVITY) * dt();
                f32 vx = BF32(rec + 0x14) * FC(0x3F666666);
                f32 vz = BF32(rec + 0x1C) * FC(0x3F666666);
                f22 = 10.0f; mag = 0x3C0;
                WF32(rec + 0x18, vy); WF32(rec + 0x14, vx); WF32(rec + 0x1C, vz);
                break;
            }
            case 2: {
                f32 g = BF32(GRAVITY) * dt() * 2.5f;
                f22 = 10.0f; f20 = 0.5f; mag = 0x320;
                WF32(rec + 0x18, BF32(rec + 0x18) - g);
                break;
            }
            case 4: {
                f32 s;
                f22 = 12.0f; mag = 0x3C0;
                b_8038DDDC_homing_steer(rec);
                s = BF32(rec + 0x1C);
                WF32(rec + 0x1C, s + (100.0f - s) * dt());
                step = BF32(rec + 0x1C) * dt();
                fwd = 1;
                break;
            }
            case 6:
                f22 = 8.0f; mag = 0x208;
                WF32(rec + 0x14, BF32(rec + 0x50) * (800.0f * dt()) + BF32(rec + 0x14));
                WF32(rec + 0x18, BF32(rec + 0x54) * (800.0f * dt()) + BF32(rec + 0x18));
                WF32(rec + 0x1C, BF32(rec + 0x58) * (800.0f * dt()) + BF32(rec + 0x1C));
                break;
            case 0: f22 = 10.0f; mag = 0x190; step = 1000.0f * dt(); fwd = 1; break;
            case 1: f22 = 3.0f;  mag = 0x72;  step = 2000.0f * dt(); fwd = 1; break;
            case 7: mag = 0x42; break;
            default: f22 = 3.0f; mag = 0x50; step = 2000.0f * dt(); fwd = 1; break;
            }
            if (fwd) {
                WF32(rec + 0x20, BF32(rec + 0x50) * step + px);
                WF32(rec + 0x24, BF32(rec + 0x54) * step + py);
                WF32(rec + 0x28, BF32(rec + 0x58) * step + pz);
            } else if (kind != 7) {
                WF32(rec + 0x20, BF32(rec + 0x14) * dt() + px);
                WF32(rec + 0x24, BF32(rec + 0x18) * dt() + py);
                WF32(rec + 0x28, BF32(rec + 0x1C) * dt() + pz);
            }
        }
        {
            u32 fx = BU32(rec + 0x5C);
            if (fx != 0) {
                WU32(fx + 8, BU32(fx + 8) | 0x10u);
                WF32(BU32(rec + 0x5C) + 0x10, BF32(rec + 0x20));
                WF32(BU32(rec + 0x5C) + 0x14, BF32(rec + 0x24));
                WF32(BU32(rec + 0x5C) + 0x18, BF32(rec + 0x28));
            }
        }

        if (BS8(rec + 6) == 7) {
            /* ---------------- 5. ring ---------------- */
            if (BU32(rec + WR_OBJ_A) != 0) {
                f32 a;
                b_8038D498_sonic_ring(rec);
                WF32(BU32(rec + WR_OBJ_A) + 0x2C, BF32(pl + 8));
                WF32(BU32(rec + WR_OBJ_A) + 0x30, BF32(pl + 12));
                WF32(BU32(rec + WR_OBJ_A) + 0x34, BF32(pl + 16));
                a = BF32(rec + 0xC);
                if (BF32(0x80394E60u) <= a) {
                    u32 e;
                    WF32(rec + 0xC, a - BF32(0x80394E64u));
                    e = 0x8012E700u + BU32(BU32(rec + WR_OBJ_A) + 4) * 68u;
                    WF32(e + 0xC, BF32(e + 0xC) + 1.0f);
                    {
                        u32 o = BU32(rec + WR_OBJ_A);
                        WF32(o + 0x08, BF32(0x8012E700u + BU32(o + 4) * 68u + 0xC));
                        o = BU32(rec + WR_OBJ_A);
                        WF32(o + 0x18, BF32(0x8012E700u + BU32(o + 4) * 68u + 0xC));
                        o = BU32(rec + WR_OBJ_A);
                        WF32(o + 0x28, BF32(0x8012E700u + BU32(o + 4) * 68u + 0xC));
                    }
                }
            }
        } else {
            s32 k;
            s32 car_hit = 0;   /* the sweep or the fuse hit a car: damage or explode, then place */

            /* ---------------- 4. collisions ---------------- */
            if (BS8(rec + 6) == 4 || BS8(rec + 6) == 6)
                hit = b_8038DA78_sweep_hit(rec, rec + 0x2C);
            else
                hit = b_8038DA78_sweep_hit(rec, prevp);
            if (hit != 0) WU8(rec + 7, (u32)(BS8(rec + 7) | 0x80));
            wall = ext_800ADD58_raycast(prevp, rec + 0x20, frame, f20, 0, 0xFFFF) != 0;
            if (wall) {
                WU8(rec + 7, (u32)(BS8(rec + 7) | 0x80));
                k = BS8(rec + 6);
                if (k == 2) {
                    if (hit != 0 || BF32(rec + 8) <= dt()) {   /* fuse expiring: explode */
                        car_hit = 1;
                    } else {
                        bounce(rec, frame, 0, FC(0x3F666666));
                        {
                            f32 r = ext_8008B2E4(3.0f);
                            u32 st[6];
                            st[0] = f2u(1.0f); st[1] = f2u(0.0f);
                            st[2] = (u32)trunc_w(r + 70.0f);
                            st[3] = (u32)BS8(rec + 4); st[4] = 0; st[5] = 0x80;
                            ext_800AEFE0(rec + 0x20, 0x801141B0u, f2u(400.0f), f2u(0.0f), st);
                        }
                    }
                } else if (k == 3) {
                    s32 fl = BS8(rec + 7);
                    if (fl & 2) {
                        if (fabsf(BF32(rec + 0x14)) < 10.0f && fabsf(BF32(rec + 0x1C)) < 10.0f) {
                            WF32(rec + 8, FC(0x33D6BF95));
                            ext_800ABCC8(0x80394CFCu /* "WPR_MINE" */, -2, rec + 0x20, 0,
                                         (u32)BS8(rec + 4), 1, 0);
                        } else {
                            bounce(rec, frame, 0, FC(0x3ECCCCCD));
                        }
                    } else {
                        WU8(rec + 7, (u32)(fl | 2));
                        bounce(rec, frame, 1, 15.0f);
                    }
                } else if (k == 4 || k == 6) {
                    u32 fx;
                    explode(rec, rec + 0x2C, mag);
                    fx = BU32(rec + 0x5C);
                    WF32(rec + 8, FC(0x33D6BF95));
                    if (fx != 0) WU32(fx + 8, BU32(fx + 8) | 0x1000u);
                } else {
                    wall_decal(rec, f22);
                }
            } else if (hit == 0) {
                k = BS8(rec + 6);
                if (BF32(rec + 8) <= dt() && (k == 2 || k == 4 || k == 6)) {
                    if (k == 4 || k == 6) explode(rec, rec + 0x2C, mag);
                    else explode(rec, prevp, mag);
                    {
                        u32 fx = BU32(rec + 0x5C);
                        if (fx != 0) WU32(fx + 8, BU32(fx + 8) | 0x1000u);
                    }
                    WF32(rec + 8, FC(0x33D6BF95));
                }
            } else {
                car_hit = 1;
            }
            if (car_hit) {
                k = BS8(rec + 6);
                WF32(rec + 8, FC(0x33D6BF95));
                if (k == 2 || k == 4 || k == 6) {
                    u32 fx = BU32(rec + 0x5C);
                    if (fx != 0) WU32(fx + 8, BU32(fx + 8) | 0x1000u);
                    if (BS8(rec + 6) == 4 || BS8(rec + 6) == 6) explode(rec, rec + 0x2C, mag);
                    else explode(rec, prevp, mag);
                } else {
                    s32 amount = mag;
                    if (BS8(rec + 7) & 1) amount = trunc_w((f32)amount * FC(0x3EB33333));
                    b_8038D3A4_apply_damage(pl, hit, amount);
                    wall_decal(rec, f22);
                }
            }
        }
        /* ---------------- 6. placement + flag phase ---------------- */
        if ((BS8(rec + 7) & 0x70) == 0) {
            WF32(rec + 0x2C, BF32(prevp));
            WF32(rec + 0x30, BF32(prevp + 4));
            WF32(rec + 0x34, BF32(prevp + 8));
        }
        {
            static const s8 res_for_kind[9] = { 2, 1, 3, -1, 7, -1, 8, 9, 1 };
            static const s8 mode_for_kind[9] = { 0, 0, 0, 2, 0, -1, 0, 1, 0 };
            kind = BU8(rec + 6);
            if (kind == 7) {
                /* ROM quirk (0x8038F480 branches past the jal): the ring object
                 * is only placed by 0x8038D200 on the frame it is created. */
                if (BU32(rec + WR_OBJ_A) == 0) {
                    WU32(rec + WR_OBJ_A, b_8038D328_fx_create(9, 0xFFFFFFFFu, 0x00800000u, 0));
                    b_8038D200_place_object(rec, 1);
                }
            } else if (kind < 9 && mode_for_kind[kind] >= 0) {
                if (res_for_kind[kind] >= 0 && BU32(rec + WR_OBJ_A) == 0)
                    WU32(rec + WR_OBJ_A, b_8038D328_fx_create(res_for_kind[kind], 0xFFFFFFFFu, 0, 0));
                b_8038D200_place_object(rec, mode_for_kind[kind]);
            }
        }
        {
            s32 fl = BS8(rec + 7);
            if (fl & 0x10) {
                WU8(rec + 7, (u32)(fl & 0xFFEF));
                WU8(rec + 7, (u32)(BS8(rec + 7) | 0x20));
            } else if (fl & 0x20) {
                WU8(rec + 7, (u32)(fl & 0xFFDF));
                WU8(rec + 7, (u32)(BS8(rec + 7) | 0x40));
            } else if (fl & 0x40) {
                WU8(rec + 7, (u32)(fl & 0xFFBF));
            }
        }
        rec = next;
    }
}

/* ------------------------------------------------------------------------
 * 0x8038FCE0, 3,056 B, hand. Battle-mode frame update (called from
 * 0x800FAA14 when gameplay mode 0x8014A110 == 6; then 0x80390F60 draws).
 *  A. shell casings (list 0x8039AE90, pool 0x8039AE80): life +0x38, gravity
 *     x2.5 on +0x40, integrate +0x2C.. by +0x3C..;
 *  B. per player: status effects (0x8038F938) when +0x38C != 0; auto-aim
 *     (0x8038F568) for weapons 0/1/6/8; weapon drop on the +0x30 action
 *     button or when ammo is 0 (kind 5 restores the car's top-speed stats
 *     from 0x8011F844[model]); refire timer +0x3AC; firing on the +0x3C
 *     button (+4 pressed, or +8 held for kind 1) creates a projectile record
 *     (pool 0x8039A520) with per-kind launch speed/life/radius, the launch
 *     offset (0x803943A4[w][model] + 0x80394B08[w]) and a spark (0x8038D054);
 *     kind 3 (mine) instead arms +0x3A4 = 1; kind 1 also ejects a casing;
 *  C. clears the decal list (0x8039A5F8 +0x10) then runs 0x8038E114 and
 *     0x8038CB20.
 * Validation: cases FCE0_*.
 * ------------------------------------------------------------------------ */

static void car_stats_restore(u32 car)
{
    u32 v = 0x8011F844u + BU8(car + 8) * 16u;
    f32 f0 = BF32(v), f2, f14;
    WF32(car + 0x108, f0);
    WF32(car + 0xFC, f0);
    f2 = BF32(v + 4);
    f14 = f2 < f0 ? BF32(car + 0xFC) : f2;
    WF32(car + 0x654, sqrtf((f14 * f14 + BF32(v + 8) * BF32(v + 8)) + BF32(v + 0xC) * BF32(v + 0xC)));
}

void b_8038FCE0_battle_frame(void)
{
    u32 c = BU32(0x8039AE90u);
    s32 i;
    u32 pl;

    /* A. casings */
    while (c != 0) {
        u32 nx = BU32(c);
        WF32(c + 0x38, BF32(c + 0x38) - dt());
        if (BF32(c + 0x38) <= 0.0f) {
            ext_80090254((s16)BU32(c + 4));
            ext_800AFA84_pool_free(0x8039AE80u, c);
        } else {
            WF32(c + 0x40, BF32(c + 0x40) - BF32(GRAVITY) * dt() * 2.5f);
            WF32(c + 0x2C, BF32(c + 0x3C) * dt() + BF32(c + 0x2C));
            WF32(c + 0x30, BF32(c + 0x40) * dt() + BF32(c + 0x30));
            WF32(c + 0x34, BF32(c + 0x44) * dt() + BF32(c + 0x34));
        }
        c = nx;
    }

    /* B. players */
    pl = PLAYER_ARRAY;
    for (i = 0; i < BS16(PLAYER_COUNT_S16); i++, pl += PLAYER_SIZE) {
        s32 ci = BS8(pl + PL_CAR);
        u32 car = car_addr(ci);
        u32 in, rec;
        s32 w, spark_type = 0, spark = 0, am;
        f32 f0;

        if (BU32(pl + PL_FLAGS) != 0) b_8038F938_status_fx(pl, car, ci);
        w = BS8(pl + PL_WEAPON);
        if (w == 0 || w == 1 || w == 6 || w == 8) b_8038F568_auto_aim(pl);
        in = BU32(pl + PL_INPUT);
        {
            int drop = (BU32(in + 0x30) & BU32(in + 4)) != 0;
            if (!drop && BS8(pl + PL_AMMO) == 0) {
                if (BS8(pl + PL_WEAPON) == 5) car_stats_restore(car);
                drop = 1;
            }
            if (drop) {
                WU8(pl + PL_WEAPON, 8);
                WU8(pl + PL_AMMO, 0xFF);
                WF32(pl + 0x3B0, 0.0f);
                WF32(pl + 0x3B4, 0.0f);
            }
        }
        f0 = BF32(pl + 0x3AC);
        if (0.0f < f0) {
            WF32(pl + 0x3AC, f0 - dt());
            f0 = BF32(pl + 0x3AC);
        }
        if (!(f0 <= 0.0f)) continue;
        if (BS8(pl + PL_AMMO) == 0) continue;
        w = BS8(pl + PL_WEAPON);
        if (w == 3) {
            if (BU32(pl + PL_3A4) != 0) continue;
            WU32(pl + PL_3A4, 1);
        } else {
            u32 v1 = BU32(pl + PL_INPUT), a0;
            if (v1 == 0) continue;
            if (w == 5) continue;
            a0 = BU32(v1 + 0x3C);
            if ((a0 & BU32(v1 + 4)) == 0) {
                if (w != 1) continue;
                if ((a0 & BU32(v1 + 8)) == 0) continue;
            }
            if (BS8(car + CAR_DEAD) != 0) continue;
            if (BS8(pl + PL_ACTIVE) == 0) continue;
            if (BS8(pl + PL_EXCLUDED) != 0) continue;
            WU8(pl + PL_3A0, 6);
        }
        /* create projectile record */
        rec = ext_8008E3C0_pool_alloc(WREC_POOL);
        if (rec == 0) continue;
        WU8(rec + 5, 0);
        WU32(rec + 0x60, 0);
        WU32(rec + 0x64, 0);
        WU8(rec + 7, 0x10);
        WU8(rec + 6, (u32)BS8(pl + PL_WEAPON));
        WF32(rec + 0x1C, 0.0f); WF32(rec + 0x18, 0.0f); WF32(rec + 0x14, 0.0f);
        WF32(rec + 0x0C, 0.0f);
        WU8(rec + 4, (u32)BS8(pl + PL_CAR));
        WF32(rec + 0x20, BF32(pl + 8)); WF32(rec + 0x24, BF32(pl + 12)); WF32(rec + 0x28, BF32(pl + 16));
        WF32(rec + 0x2C, BF32(pl + 8)); WF32(rec + 0x30, BF32(pl + 12)); WF32(rec + 0x34, BF32(pl + 16));
        ext_8008D6B0_mtx_copy(pl + PL_MTX, rec + 0x38);
        if (BS8(rec + 6) != 3)
            ext_800B61A8_sound(BU32(0x803942C0u + (u32)(BS8(pl + PL_WEAPON) * 4)), BS8(pl + PL_CAR), 1, 1);
        switch ((u32)BS8(rec + 6)) {
        case 0:
            WF32(pl + 0x3AC, BF32(0x80394EB8u)); WF32(rec + 8, 4.0f); WF32(rec + 0x10, 0.5f);
            ext_80090F44_rot(BF32(pl + 0x3B0), rec + 0x38);
            break;
        case 8:
            WF32(pl + 0x3AC, BF32(0x80394EB8u)); WF32(rec + 8, 4.0f); WF32(rec + 0x10, 0.5f);
            ext_80090E9C_rot(-BF32(pl + 0x3B4), rec + 0x38);
            ext_80090F44_rot(BF32(pl + 0x3B0), rec + 0x38);
            break;
        case 2:
            spark_type = 1; spark = 1;
            ext_80090F44_rot(0.5f, rec + 0x38);
            WF32(pl + 0x3AC, BF32(0x80394EB8u));
            WF32(rec + 8, BF32(0x80394EE0u));
            WF32(rec + 0x10, 15.0f);
            WF32(rec + 0x14, BF32(rec + 0x50) * 75.0f + BF32(pl + 0x14));
            WF32(rec + 0x18, BF32(rec + 0x54) * 75.0f + BF32(pl + 0x18));
            WF32(rec + 0x1C, BF32(rec + 0x58) * 75.0f + BF32(pl + 0x1C));
            break;
        case 4:
            spark_type = 0; spark = 1;
            WF32(pl + 0x3AC, 1.0f); WF32(rec + 8, 15.0f); WF32(rec + 0x10, 2.0f);
            WF32(rec + 0x1C, (BF32(rec + 0x58) * BF32(pl + 0x1C) +
                              (BF32(pl + 0x14) * BF32(rec + 0x50) + BF32(pl + 0x18) * BF32(rec + 0x54))) + 165.0f);
            break;
        case 6:
            spark_type = 2; spark = 1;
            WF32(pl + 0x3AC, BF32(0x80394EB8u)); WF32(rec + 8, 10.0f); WF32(rec + 0x10, 1.0f);
            ext_80090F44_rot(BF32(pl + 0x3B0), rec + 0x38);
            WF32(rec + 0x14, BF32(rec + 0x50) * 50.0f + BF32(pl + 0x14));
            WF32(rec + 0x18, BF32(rec + 0x54) * 50.0f + BF32(pl + 0x18));
            WF32(rec + 0x1C, BF32(rec + 0x58) * 50.0f + BF32(pl + 0x1C));
            break;
        case 7:
            WF32(pl + 0x3AC, 1.0f); WF32(rec + 8, 1.0f); WF32(rec + 0x10, 2.0f);
            break;
        case 1: {
            f32 r;
            u32 cs;
            WF32(pl + 0x3AC, BF32(0x80394EE4u)); WF32(rec + 8, 4.0f); WF32(rec + 0x10, 0.25f);
            r = ext_8008B2E4(BF32(0x80394EE8u));
            ext_80090E9C_rot((r - BF32(0x80394EECu)) - BF32(pl + 0x3B4), rec + 0x38);
            r = ext_8008B2E4(BF32(0x80394EF0u));
            ext_80090F44_rot((r - BF32(0x80394EF4u)) + BF32(pl + 0x3B0), rec + 0x38);
            cs = ext_8008E3C0_pool_alloc(0x8039AE80u);
            if (cs != 0) {
                u32 tab = 0x803943A4u + BU8(car + 8) * 12u;
                f32 e0 = BF32(0x80394AFCu) + BF32(tab + 0x9C);
                f32 e1 = BF32(0x80394B00u) + BF32(0x803943A4u + BU8(car + 8) * 12u + 0xA0);
                f32 e2 = BF32(0x80394B04u) + BF32(0x803943A4u + BU8(car + 8) * 12u + 0xA4);
                WF32(cs + 0x2C, e2 * BF32(pl + 0x44) + BF32(rec + 0x20));
                WF32(cs + 0x30, e2 * BF32(pl + 0x48) + BF32(rec + 0x24));
                WF32(cs + 0x34, e2 * BF32(pl + 0x4C) + BF32(rec + 0x28));
                WF32(cs + 0x2C, e1 * BF32(pl + 0x38) + BF32(cs + 0x2C));
                WF32(cs + 0x30, e1 * BF32(pl + 0x3C) + BF32(cs + 0x30));
                WF32(cs + 0x34, e1 * BF32(pl + 0x40) + BF32(cs + 0x34));
                WF32(cs + 0x2C, e0 * BF32(pl + 0x2C) + BF32(cs + 0x2C));
                WF32(cs + 0x30, e0 * BF32(pl + 0x30) + BF32(cs + 0x30));
                WF32(cs + 0x34, e0 * BF32(pl + 0x34) + BF32(cs + 0x34));
                ext_8008D6B0_mtx_copy(pl + PL_MTX, cs + 8);
                r = ext_8008B2E4(BF32(0x80394EF8u));
                ext_8009EA68_rot(r + BF32(0x80394EFCu), cs + 8);
                WU32(cs + 4, ext_8008E398(BU32(0x80399B18u), cs + 8, 0xFFFFFFFFu, 0));
                r = ext_8008B2E4(BF32(0x80394F00u));
                {
                    f32 k = BF32(0x80394F04u);
                    WF32(cs + 0x38, r + 0.5f);
                    WF32(cs + 0x3C, BF32(cs + 0x14) * 28.0f + BF32(pl + 0x14));
                    WF32(cs + 0x40, BF32(cs + 0x18) * 28.0f + BF32(pl + 0x18));
                    WF32(cs + 0x44, BF32(cs + 0x1C) * 28.0f + BF32(pl + 0x1C));
                    WF32(cs + 0x44, BF32(cs + 0x44) * k);
                    WF32(cs + 0x40, BF32(cs + 0x40) * k);
                    WF32(cs + 0x3C, BF32(cs + 0x3C) * k);
                }
            }
            break;
        }
        default:
            break;
        }
        /* launch offset */
        {
            f32 o0, o1, o2;
            w = BS8(pl + PL_WEAPON);
            if (w >= 8) {
                o0 = BF32(0x80394B08u + (u32)(BS8(pl + PL_WEAPON) * 12) + 0);
                o1 = BF32(0x80394B08u + (u32)(BS8(pl + PL_WEAPON) * 12) + 4);
                o2 = BF32(0x80394B08u + (u32)(BS8(pl + PL_WEAPON) * 12) + 8);
            } else {
                u32 m = BU8(car + 8);
                o0 = BF32(0x803943A4u + (u32)(w * 156) + m * 12u + 0) + BF32(0x80394B08u + (u32)(w * 12) + 0);
                w = BS8(pl + PL_WEAPON); m = BU8(car + 8);
                o1 = BF32(0x803943A4u + (u32)(w * 156) + m * 12u + 4) + BF32(0x80394B08u + (u32)(w * 12) + 4);
                w = BS8(pl + PL_WEAPON); m = BU8(car + 8);
                o2 = BF32(0x803943A4u + (u32)(w * 156) + m * 12u + 8) + BF32(0x80394B08u + (u32)(w * 12) + 8);
            }
            WF32(rec + 0x20, o2 * BF32(pl + 0x44) + BF32(rec + 0x20));
            WF32(rec + 0x24, o2 * BF32(pl + 0x48) + BF32(rec + 0x24));
            WF32(rec + 0x28, o2 * BF32(pl + 0x4C) + BF32(rec + 0x28));
            WF32(rec + 0x20, o1 * BF32(pl + 0x38) + BF32(rec + 0x20));
            WF32(rec + 0x24, o1 * BF32(pl + 0x3C) + BF32(rec + 0x24));
            WF32(rec + 0x28, o1 * BF32(pl + 0x40) + BF32(rec + 0x28));
            WF32(rec + 0x20, o0 * BF32(pl + 0x2C) + BF32(rec + 0x20));
            WF32(rec + 0x24, o0 * BF32(pl + 0x30) + BF32(rec + 0x24));
            WF32(rec + 0x28, o0 * BF32(pl + 0x34) + BF32(rec + 0x28));
        }
        if (spark) WU32(rec + 0x5C, b_8038D054_spawn_particle(spark_type, rec + 0x20, rec + 0x20));
        else WU32(rec + 0x5C, 0);
        am = BS8(pl + PL_AMMO);
        if (am > 0) {
            w = BS8(pl + PL_WEAPON);
            if (w != 5 && w != 3) WU8(pl + PL_AMMO, (u32)(am - 1));
        }
    }

    /* C. decals, projectiles, then 0x8038CB20 */
    {
        u32 d = BU32(0x8039A5F8u + 0x10);
        while (d != 0) {
            u32 nx = BU32(d);
            ext_8008D0C0(BU32(d + 4));
            ext_800AFA84_pool_free(0x8039A5F8u, d);
            d = nx;
        }
    }
    b_8038E114_weapons_update();
    b_8038CB20();
}

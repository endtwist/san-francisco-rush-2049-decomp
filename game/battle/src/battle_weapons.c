/*
 * battle_weapons — weapon projectile helpers: sparks, ring, swept collision, homing, auto-aim, status effects.
 *
 * A weapon projectile record is 0x68 bytes (list head 0x8039A530): next, owner car, hit
 * mask, kind, flags, timers, radius, position, previous position, orientation, effect
 * pointer and two scene-object nodes. b_8038D054_spawn_particle takes a spark node from a
 * pool by type 0 to 3. b_8038D200_place_object places the record's object at its position
 * with the matrix chosen by mode and scaled by its flags. b_8038D498_sonic_ring grows the
 * kind-7 ring and hits every live car inside once, by tier (800, 400 or 200 damage) with an
 * impulse. b_8038DA78_sweep_hit tests the segment from the previous to the current
 * position against the enemy cars and returns the hit record. b_8038DDDC_homing_steer
 * turns the record toward the nearest enemy in front. b_8038F568_auto_aim steers the
 * player's aim angles toward the nearest enemy in view, leading the target.
 * b_8038F938_status_fx runs the armour timer and the shield bubble phases (grow, hold, shrink).
 * b_8038CB20 is the smoke-trail pass that fades trail segments and emits trail quads.
 *
 * ROM: 0x8038D054 (340 bytes)  b_8038D054_spawn_particle
 * ROM: 0x8038D200 (296 bytes)  b_8038D200_place_object
 * ROM: 0x8038D498 (768 bytes)  b_8038D498_sonic_ring
 * ROM: 0x8038DA78 (868 bytes)  b_8038DA78_sweep_hit
 * ROM: 0x8038DDDC (684 bytes)  b_8038DDDC_homing_steer
 * ROM: 0x8038F568 (976 bytes)  b_8038F568_auto_aim
 * ROM: 0x8038F938 (928 bytes)  b_8038F938_status_fx
 * ROM: 0x8038CB20 (1332 bytes)  b_8038CB20
 */
#include "battle.h"
#include "bx_ext.h"
#include <math.h>

#ifndef FRAME_DT
#define FRAME_DT 0x8002EB94u     /* f32 frame time used by timers */
#endif

#ifndef BX_DT_DEFINED
#define BX_DT_DEFINED
static inline f32 dt(void) { return BF32(FRAME_DT); }
#endif

/* ------------------------------------------------------------------------
 * 0x8038D054, 340 B, hand. Spawn a particle node from pool 0x80395EE8 at
 * pos (a1). type 0..3 selects (flags +8, rise): 0 -> (1, 0.75), 1 -> (2, 0.5),
 * 2 -> (4, 0.35f), 3 -> (8, 0.025f, and +0xC = 0). Returns node or 0.
 * Type > 3: the ROM reads its stack word sp+0x18, which nothing in the
 * function writes (whatever an earlier call left there). Its only caller,
 * 0x803907E0 in 0x8038FCE0, passes 0, 1 or 2, so the path is unreachable in
 * the game; rather than invent a value the port stops loudly there
 * (bx_fault). The third argument is unused.
 * Validation: case D054_*.
 * ------------------------------------------------------------------------ */
u32 b_8038D054_spawn_particle(s32 type, u32 pos, u32 unused)
{
    u32 n = ext_8008E3C0_pool_alloc(0x80395EE8u);
    f32 rise = 0.0f;
    (void)unused;
    if (n == 0) return 0;
    WF32(n + 0xC, FC(0x3DCCCCCD));
    switch (type) {
    case 0: rise = 0.75f; WU32(n + 8, 1); break;
    case 1: rise = 0.5f;  WU32(n + 8, 2); break;
    case 2: rise = FC(0x3EB33333); WU32(n + 8, 4); break;
    case 3: WF32(n + 0xC, 0.0f); rise = FC(0x3CCCCCCD); WU32(n + 8, 8); break;
    default: bx_fault("0x8038D054: type > 3 reads uninitialised stack word sp+0x18 (unreachable from 0x803907E0)");
    }
    WF32(n + 0x10, BF32(pos)); WF32(n + 0x14, BF32(pos + 4)); WF32(n + 0x18, BF32(pos + 8));
    WF32(n + 0x1C, BF32(pos)); WF32(n + 0x20, BF32(pos + 4)); WF32(n + 0x24, BF32(pos + 8));
    WF32(n + 0x28, BF32(pos)); WF32(n + 0x2C, BF32(pos + 4)); WF32(n + 0x30, BF32(pos + 8));
    WF32(n + 0x34, BF32(pos));
    WF32(n + 0x38, BF32(pos + 4));
    WF32(n + 0x2C, BF32(n + 0x2C) - rise);
    WF32(n + 0x3C, BF32(pos + 8));
    WF32(n + 0x38, BF32(n + 0x38) + rise);
    return n;
}

/* ------------------------------------------------------------------------
 * 0x8038D200, 296 B, hand. PRIVATE: s1 = record, a0 = mode. Place the
 * record's primary object (+0x60) at the record position; mode 1 copies the
 * fixed matrix 0x8011418C, mode 2 keeps it, others copy the record matrix
 * (+0x38). Flags (+7) & 0x70 scale the matrix (rows at obj+0x20..0x28) by
 * 0.2f (flag 0x80 with 0x10 and kind 1/8, or 0x80 with kind 0) or 0.4f
 * (kind 0, no 0x80); flag 2 adds a 0.18f rotation (0x80090F44).
 * Validation: case D200_* (captured from 0x8038E114).
 * ------------------------------------------------------------------------ */
void b_8038D200_place_object(u32 rec, s32 mode)
{
    u32 obj = BU32(rec + 0x60);
    s32 fl;
    WF32(obj + 0x2C, BF32(rec + 0x20));
    WF32(obj + 0x30, BF32(rec + 0x24));
    WF32(obj + 0x34, BF32(rec + 0x28));
    if (mode == 1) ext_8008D6B0_mtx_copy(0x8011418Cu, obj + 8);
    else if (mode != 2) ext_8008D6B0_mtx_copy(rec + 0x38, obj + 8);
    fl = BS8(rec + 7);
    if (fl & 0x70) {
        int scale02 = 0, scale04 = 0;
        if ((fl & 0x80) && (fl & 0x10)) {
            s32 k = BS8(rec + 6);
            if (k == 1 || k == 8) scale02 = 1;
            else if (k == 0) scale02 = 1;            /* falls to the kind-0 test with 0x80 set */
        } else {
            if (BS8(rec + 6) == 0) {
                if (fl & 0x80) scale02 = 1; else scale04 = 1;
            }
        }
        if (scale02 || scale04) {
            f32 s = scale02 ? FC(0x3E4CCCCD) : FC(0x3ECCCCCD);
            WF32(obj + 0x20, BF32(obj + 0x20) * s);
            WF32(obj + 0x24, BF32(obj + 0x24) * s);
            WF32(obj + 0x28, BF32(obj + 0x28) * s);
            fl = BS8(rec + 7);
        }
    }
    if (fl & 2) ext_80090F44_rot(FC(0x3E3851EC), obj + 8);
}

/* ------------------------------------------------------------------------
 * 0x8038D498, 768 B, hand. PRIVATE: s2 = record. Kind-7 expanding ring:
 * radius r = f32 table 0x8012E70C[obj->handle * 17]; tier r<=8: 800 dmg,
 * x1.0; r<=20: 400, x0.6f; else 200, x0.5. Each live car (by loop index:
 * car[i]+0x6C4 == -1, active, not the owner, not yet in hit mask +5) within
 * (4r)^2 of the ring centre (obj +0x2C) is hit once: mask |= 1<<car,
 * 0x8038D3A4 damage, and an impulse (330000 * unit dir, +66000 up) * tier,
 * rotated by the car frame (0x800A61B0), added to car +0x124.. and (with the
 * vertical component zeroed) to car +0x13C...
 * Validation: case D498_*.
 * ------------------------------------------------------------------------ */
void b_8038D498_sonic_ring(u32 rec)
{
    u32 src = player_addr(BS8(rec + 4));
    u32 obj = BU32(rec + 0x60);
    f32 r = BF32(0x8012E70Cu + BU32(obj + 4) * 68u);
    f32 tier; s32 dmg;
    f32 cx, cy, cz;
    u32 t = PLAYER_ARRAY;
    s32 i;

    if (r <= 8.0f) { tier = 1.0f; dmg = 800; }
    else if (r <= 20.0f) { tier = FC(0x3F19999A); dmg = 400; }
    else { tier = 0.5f; dmg = 200; }
    cx = BF32(obj + 0x2C);
    cy = BF32(BU32(rec + 0x60) + 0x30);
    cz = BF32(BU32(rec + 0x60) + 0x34);
    if (BS16(PLAYER_COUNT_S16) <= 0) return;
    for (i = 0; ; ) {
        s32 car = BS8(t + PL_CAR);
        if (car != BS8(rec + 4) &&
            BS16(car_addr(i) + 0x6C4) == -1 &&
            BS8(t + PL_ACTIVE) != 0 &&
            (BS8(rec + 5) & (1 << car)) == 0) {
            f32 dx = BF32(t + 8) - cx, dy = BF32(t + 12) - cy, dz = BF32(t + 16) - cz;
            f32 d2 = dz * dz + (dx * dx + dy * dy);
            f32 R = r * 4.0f;
            if (d2 <= R * R) {
                u32 v = bx_scratch_alloc(12), o = bx_scratch_alloc(12);
                f32 d;
                u32 c;
                WU8(rec + 5, (u32)(BS8(rec + 5) | (1 << BS8(t + PL_CAR))));
                b_8038D3A4_apply_damage(src, t, dmg);
                d = sqrtf(d2);
                WF32(v + 8, (dz / d) * FC(0x48A12200) * tier);
                WF32(v + 4, ((dy / d) * FC(0x48A12200) + FC(0x4780E800)) * tier);
                WF32(v + 0, (dx / d) * FC(0x48A12200) * tier);
                ext_800A61B0(v, o, t + PL_MTX);
                c = car_addr(BS8(t + PL_CAR));
                WF32(c + 0x124, BF32(o + 0) + BF32(c + 0x124));
                WF32(c + 0x128, BF32(o + 4) + BF32(c + 0x128));
                WF32(c + 0x12C, BF32(o + 8) + BF32(c + 0x12C));
                WF32(o + 4, 0.0f);
                WF32(c + 0x13C, BF32(o + 0) + BF32(c + 0x13C));
                WF32(c + 0x140, BF32(o + 4) + BF32(c + 0x140));
                WF32(c + 0x144, BF32(o + 8) + BF32(c + 0x144));
            }
        }
        i++;
        t += PLAYER_SIZE;
        if (!(i < BS16(PLAYER_COUNT_S16))) break;
    }
}

/* ------------------------------------------------------------------------
 * 0x8038DA78, 868 B, hand. PRIVATE: s1 = record, s2 -> previous position;
 * returns the hit player record (v0) or 0. Swept collision of the segment
 * prev -> rec position against every enemy car (by loop index: car[i]+0x6C4
 * == -1, active, alive). Plane parameter t = ((P-prev).n) / (D.n) with
 * n = (-Dx, 0, -Dz); accept 0 <= t <= t_best (t_best starts 1.0); hit point H
 * must satisfy -radius <= (H-P).y <= 3.5+radius and |(H-P).xz| <= radius+6.75-0.5.
 * A kind-5 (shielded) target inside |angle| < 1.35f sets rec flag 1.
 * The record position snaps to H. Kind 3 never collides.
 * Validation: case DA78_*.
 * ------------------------------------------------------------------------ */
u32 b_8038DA78_sweep_hit(u32 rec, u32 prev)
{
    f32 dx, dy, dz, nx, ny, nz, den, tbest;
    u32 hit = 0, t = PLAYER_ARRAY;
    s32 i;

    if (BS8(rec + 6) == 3) return 0;
    dx = BF32(rec + 0x20) - BF32(prev + 0);
    dy = BF32(rec + 0x24) - BF32(prev + 4);
    dz = BF32(rec + 0x28) - BF32(prev + 8);
    nx = -dx; ny = 0.0f; nz = -dz;
    den = nz * dz + (dx * nx + dy * ny);
    if (fabsf(den) < FC(0x3A83126F)) return 0;
    tbest = 1.0f;
    if (BS16(PLAYER_COUNT_S16) <= 0) return 0;
    for (i = 0; ; ) {
        u32 c = car_addr(i);
        if (BS8(t + PL_CAR) != BS8(rec + 4) &&
            BS16(c + 0x6C4) == -1 &&
            BS8(t + PL_ACTIVE) != 0 &&
            BS8(c + CAR_DEAD) == 0) {
            f32 ex = BF32(t + 8) - BF32(prev + 0);
            f32 ey = BF32(t + 12) - BF32(prev + 4);
            f32 ez = BF32(t + 16) - BF32(prev + 8);
            f32 tt = (nz * ez + (ex * nx + ey * ny)) / den;
            if (!(tt < 0.0f) && !(tbest < tt)) {
                f32 hx = dx * tt + BF32(prev + 0);
                f32 hy = dy * tt + BF32(prev + 4);
                f32 hz = dz * tt + BF32(prev + 8);
                f32 rx = hx - BF32(t + 8), ry = hy - BF32(t + 12), rz = hz - BF32(t + 16);
                f32 rad = BF32(rec + 0x10);
                if (!(ry < -rad) && !(3.5f + rad < ry)) {
                    f32 dist = sqrtf(rz * rz + rx * rx);
                    if (!((rad + 6.75f) - 0.5f < dist)) {
                        if (BS8(t + PL_WEAPON) == 5) {
                            u32 v = bx_scratch_alloc(12), o = bx_scratch_alloc(12);
                            f32 ang;
                            WF32(v + 0, BF32(prev + 0) - BF32(rec + 0x20));
                            WF32(v + 4, BF32(prev + 4) - BF32(rec + 0x24));
                            WF32(v + 8, BF32(prev + 8) - BF32(rec + 0x28));
                            ext_800A61B0(v, o, t + PL_MTX);
                            ang = fabsf(ext_8008C768(BF32(o + 0), BF32(o + 8)));
                            if (ang < FC(0x3FACCCCD)) WU8(rec + 7, (u32)(BS8(rec + 7) | 1));
                        }
                        hit = t;
                        tbest = tt;
                        WF32(rec + 0x20, hx);
                        WF32(rec + 0x24, hy);
                        WF32(rec + 0x28, hz);
                    }
                }
            }
        }
        i++;
        t += PLAYER_SIZE;
        if (!(i < BS16(PLAYER_COUNT_S16))) break;
    }
    return hit;
}

/* ------------------------------------------------------------------------
 * 0x8038DDDC, 684 B, hand. a0 = record. Homing steer: nearest enemy car
 * (alive, active, not excluded, other team) whose position in the record's
 * frame (0x800A61B0 with rec+0x38) lies in the forward pyramid z >= 0,
 * |x| <= z, |y| <= z and closer than 2000; turns the record matrix by
 * -/+0.04 (0x80090E9C, x > 0 / else) and +/-0.03 (0x80090F44, y > 0 / else).
 * Validation: case DDDC_*.
 * ------------------------------------------------------------------------ */
void b_8038DDDC_homing_steer(u32 rec)
{
    f32 best = 2000.0f, bx = 0.0f, by = 0.0f;
    u32 t = PLAYER_ARRAY;
    if (PLAYER_ARRAY + (u32)BS16(PLAYER_COUNT_S16) * PLAYER_SIZE >= PLAYER_ARRAY + 1) {
        do {
            s32 car = BS8(t + PL_CAR), own = BS8(rec + 4);
            if (car != own &&
                BS8(CAR_TEAM_TABLE + (u32)own) != BS8(CAR_TEAM_TABLE + (u32)car) &&
                BS8(car_addr(car) + CAR_DEAD) == 0 &&
                BS8(t + PL_ACTIVE) != 0 &&
                BS8(t + PL_EXCLUDED) == 0) {
                u32 v = bx_scratch_alloc(12), o = bx_scratch_alloc(12);
                f32 x, y, z;
                WF32(v + 0, BF32(t + 8) - BF32(rec + 0x20));
                WF32(v + 4, BF32(t + 12) - BF32(rec + 0x24));
                WF32(v + 8, BF32(t + 16) - BF32(rec + 0x28));
                ext_800A61B0(v, o, rec + 0x38);
                z = BF32(o + 8); x = BF32(o + 0); y = BF32(o + 4);
                if (!(z < 0.0f) && !(x < -z) && !(z < x) && !(y < -z) && !(z < y)) {
                    f32 d = sqrtf(z * z + (x * x + y * y));
                    if (!(best <= d)) { best = d; bx = x; by = y; }
                }
            }
            t += PLAYER_SIZE;
        } while (t < PLAYER_ARRAY + (u32)BS16(PLAYER_COUNT_S16) * PLAYER_SIZE);
    }
    if (best < 2000.0f) {
        if (0.0f < bx) ext_80090E9C_rot(FC(0xBD23D70A), rec + 0x38);
        else           ext_80090E9C_rot(FC(0x3D23D70A), rec + 0x38);
        if (0.0f < by) ext_80090F44_rot(FC(0x3CF5C28F), rec + 0x38);
        else           ext_80090F44_rot(FC(0xBCF5C28F), rec + 0x38);
    }
}

/* ------------------------------------------------------------------------
 * 0x8038F568, 976 B, hand. a0 = player. Auto-aim: for each enemy car, lead
 * the target by -(lead) along the player's matrix row +0x38, where lead =
 * weapon table 0x80394B08[w].f4 (+ per-car-model 0x803943A4[w][model].f4 when
 * w < 8); keep the nearest (by local z <= 2000) inside |x| <= z/2, |y| <= z,
 * z >= 0 and steer the aim angles +0x3B4 (yaw, atan(x,z)) and +0x3B0 (pitch,
 * atan(y,z)) toward it in 0.01 steps (toward 0 when nothing is in view).
 * Validation: case F568_*.
 * ------------------------------------------------------------------------ */
void b_8038F568_auto_aim(u32 pl)
{
    f32 best = 2000.0f, yaw_t = 0.0f, pitch_t = 0.0f, f0;
    u32 t = PLAYER_ARRAY;
    if (PLAYER_ARRAY + (u32)BS16(PLAYER_COUNT_S16) * PLAYER_SIZE >= PLAYER_ARRAY + 1) {
        do {
            s32 car = BS8(t + PL_CAR), own = BS8(pl + PL_CAR);
            if (car != own &&
                BS8(CAR_TEAM_TABLE + (u32)own) != BS8(CAR_TEAM_TABLE + (u32)car) &&
                BS8(car_addr(car) + CAR_DEAD) == 0 &&
                BS8(t + PL_ACTIVE) != 0 &&
                BS8(t + PL_EXCLUDED) == 0) {
                u32 v = bx_scratch_alloc(12), o = bx_scratch_alloc(12);
                s32 w = BS8(pl + PL_WEAPON);
                f32 lead, x, y, z;
                f32 rx = BF32(t + 8) - BF32(pl + 8);
                f32 ry = BF32(t + 12) - BF32(pl + 12);
                f32 rz = BF32(t + 16) - BF32(pl + 16);
                if (w < 8) {
                    u32 model = BU8(car_addr(BS8(pl + PL_CAR)) + 8);
                    f32 a = BF32(0x803943A4u + (u32)(w * 156) + model * 12u + 4u);
                    f32 b = BF32(0x80394B08u + (u32)(w * 12) + 4u);
                    lead = (a + b) * -1.0f;
                } else {
                    lead = BF32(0x80394B08u + (u32)(w * 12) + 4u) * -1.0f;
                }
                WF32(v + 0, BF32(pl + 0x38) * lead + rx);
                WF32(v + 4, BF32(pl + 0x3C) * lead + ry);
                WF32(v + 8, BF32(pl + 0x40) * lead + rz);
                ext_800A61B0(v, o, pl + PL_MTX);
                z = BF32(o + 8);
                if (!(z < 0.0f)) {
                    x = BF32(o + 0);
                    if (!(x < z * -0.5f) && !(z * 0.5f < x)) {
                        y = BF32(o + 4);
                        if (!(y < -z) && !(z < y) && !(best < z)) {
                            best = z;
                            yaw_t = ext_8008C768(x, z);
                            pitch_t = ext_8008C768(BF32(o + 4), BF32(o + 8));
                        }
                    }
                }
            }
            t += PLAYER_SIZE;
        } while (t < PLAYER_ARRAY + (u32)BS16(PLAYER_COUNT_S16) * PLAYER_SIZE);
    }
    f0 = BF32(pl + 0x3B4);
    if (yaw_t < f0) WF32(pl + 0x3B4, f0 - FC(0x3C23D70A));
    else if (f0 < yaw_t) WF32(pl + 0x3B4, f0 + FC(0x3C23D70A));
    f0 = BF32(pl + 0x3B0);
    if (pitch_t < f0) WF32(pl + 0x3B0, f0 - FC(0x3C23D70A));
    else if (f0 < pitch_t) WF32(pl + 0x3B0, f0 + FC(0x3C23D70A));
}

/* ------------------------------------------------------------------------
 * 0x8038F938, 928 B, hand. PRIVATE: s2 = player, s3 = car, s0 = player+0x38C
 * (status word, then f32 +4 timer, +8 phase timer, +0xC scale, +0x10 spin),
 * s5 = car index. Status bit 1: armour timer runs down by the frame time;
 * at <= 0 or car death -> +0x3A2 = 2, +0x3A1 = 0x10, +0x3A8 = 0.666667.
 * Status bit 2: shield bubble (0x80394F90 + 52*car: handle, 3x3, position)
 * follows the player, spins (+0x10 -= 0.005), and runs a grow (8) / hold (4)
 * / shrink (0x10) phase machine on +8/+0xC (max scale per car model table
 * 0x80394358); ends by clearing bits 0x1E and releasing the object. The
 * bubble object is created on demand (0x8008E398 with res 0x80399B54) and
 * coloured with 0x8039438C, alpha = max(+0x3A1, 0x30) while armoured.
 * Validation: case F938_*.
 * ------------------------------------------------------------------------ */
static void f938_end(u32 st, u32 ent, u32 v0)
{
    u32 h;
    WF32(st + 8, 0.0f);
    WU32(st, v0 & 0xFFFFFFE1u);   /* ROM: and with -0x1F (clears 0x1E, keeps bit 0) */
    h = BU32(ent);
    if (h != 0xFFFFFFFFu) {
        ext_80090254((s16)h);
        WU32(ent, 0xFFFFFFFFu);
    }
}

void b_8038F938_status_fx(u32 pl, u32 car, s32 car_index)
{
    u32 st = pl + PL_FLAGS;
    u32 col = BU32(0x8039438Cu);
    u32 v0, ent, mtx, h;
    int a;

    if (BU32(st) & 1u) {
        if (BS8(pl + PL_3A2) != 2) {
            int expire = 0;
            WF32(st + 4, BF32(st + 4) - dt());
            if (BF32(st + 4) <= 0.0f) { WF32(st + 4, 0.0f); expire = 1; }
            else if (BS8(car + CAR_DEAD) != 0) { WF32(st + 4, 0.0f); expire = 1; }
            if (expire) {
                WU8(pl + PL_3A2, 2);
                WU8(pl + 0x3A1, 0x10);
                WF32(pl + 0x3A8, FC(0x3F2AAAB0));
            }
        }
    }
    v0 = BU32(st);
    if (!(v0 & 2u)) return;
    ent = 0x80394F90u + (u32)car_index * 52u;
    if (BS8(car + CAR_DEAD) != 0) { f938_end(st, ent, v0); return; }
    WF32(ent + 0x28, BF32(pl + 8));
    WF32(ent + 0x2C, BF32(pl + 12));
    WF32(ent + 0x30, BF32(pl + 16));
    mtx = ent + 4;
    ext_8008D6B0_mtx_copy(pl + PL_MTX, mtx);
    ext_80090F44_rot(BF32(st + 0x10), mtx);
    WF32(st + 0x10, BF32(st + 0x10) - FC(0x3BA3D70A));
    WF32(st + 8, BF32(st + 8) - dt());
    if (BF32(st + 8) <= 0.0f) {
        v0 = BU32(st);
        if (v0 & 8u) {
            u32 tab = 0x80394358u;
            f32 f0 = BF32(st + 0xC);
            f32 f2 = BF32(tab + BU8(car + 8) * 4u);
            if (f2 <= f0) {
                u32 w = v0 & ~8u;
                WU32(st, w);
                WF32(st + 0xC, f2);
                WU32(st, w | 4u);
                WF32(st + 8, 30.0f);
            } else {
                WF32(st + 0xC, f0 + BF32(0x80394EA0u));
                f2 = BF32(tab + BU8(car + 8) * 4u);
                if (f2 < BF32(st + 0xC)) WF32(st + 0xC, f2);
                WF32(st + 8, BF32(0x80394EA4u));
            }
        } else if (v0 & 0x10u) {
            f32 f0 = BF32(st + 0xC);
            if (f0 <= BF32(0x80394EA8u)) { f938_end(st, ent, v0); return; }
            WF32(st + 0xC, f0 - BF32(0x80394EACu));
            WF32(st + 8, BF32(0x80394EB0u));
        } else {
            u32 w = v0 & ~4u;
            WU32(st, w);
            WU32(st, w | 0x10u);
            WF32(st + 8, BF32(0x80394EB4u));
        }
    }
    for (a = 0; a < 3; a++) {
        u32 row = ent + (u32)a * 12u;
        f32 m0 = BF32(row + 4) * BF32(st + 0xC);
        f32 m1, m2;
        f32 n1 = BF32(row + 8);
        WF32(row + 4, m0);
        m1 = n1 * BF32(st + 0xC);
        {
            f32 n2 = BF32(row + 0xC);
            WF32(row + 8, m1);
            m2 = n2 * BF32(st + 0xC);
        }
        WF32(row + 0xC, m2);
    }
    h = BU32(ent);
    if (h == 0xFFFFFFFFu) {
        h = ext_8008E398(BU32(0x80399B54u), mtx, 0xFFFFFFFFu, 0x00802000u);
        WU32(ent, h);
    }
    {
        u32 c = bx_scratch_alloc(4);
        WU32(c, col);
        if (BU32(pl + PL_FLAGS) & 1u) {
            u32 a8 = BU8(pl + 0x3A1);
            WU8(c + 3, a8 < 0x30 ? 0x30 : a8);
        }
        ext_8008E06C_obj_color((s16)h, c);
    }
}

/* ------------------------------------------------------------------------
 * 0x8038CB20, 1,332 B, hand. Smoke-trail pass (end of 0x8038FCE0):
 *  1. trail segments (pool 0x80396B80, head +0x10): life +0xC; when the
 *     owning particle (+0x18) is flagged 0x1000 life clamps to 0.2; below 0.2
 *     the segment fades: every 1/30 s (or every frame if the particle has
 *     flag 8) alpha +0x17 -= 0x17 via 0x8008C074, freed when alpha < 0x17;
 *  2. particles from 0x8038D054 (pool 0x80395EE8, head 0x80395EF8): flag
 *     0x1000 frees; while +0xC >= 0 it counts down and (flag 0x10, no 0x2000)
 *     re-centres its quad on +0x10..; when it expires and flag 0x10 is set it
 *     emits one trail quad (0x800A78BC, colour/size by type flag 1/2/4/8 from
 *     0x80394394, life halved with >= 3 players @0x8014A108).
 * Validation: cases CB20_*.
 * ------------------------------------------------------------------------ */
void b_8038CB20(void)
{
    u32 s0 = BU32(0x80396B90u);
    while (s0 != 0) {
        u32 nx = BU32(s0);
        f32 f0;
        s32 free_seg = 0;   /* the segment is dead: release its quad and the pool entry */
        WF32(s0 + 0xC, BF32(s0 + 0xC) - dt());
        f0 = BF32(s0 + 0xC);
        if (f0 <= 0.0f) {
            free_seg = 1;
        } else {
            if (BU32(BU32(s0 + 0x18) + 8) & 0x1000u) {
                WF32(s0 + 0xC, FC(0x3E4CCCCD));
                f0 = BF32(s0 + 0xC);
            }
            if (f0 <= BF32(0x80394D94u)) {
                WF32(s0 + 0x10, BF32(s0 + 0x10) - dt());
                if (BF32(s0 + 0x10) <= 0.0f) {
                    u32 a;
                    if (BU32(BU32(s0 + 0x18) + 8) & 8u) WF32(s0 + 0x10, 0.0f);
                    else WF32(s0 + 0x10, BF32(0x80394D90u));
                    a = BU8(s0 + 0x17);
                    if (a < 0x17) {
                        free_seg = 1;
                    } else {
                        WU8(s0 + 0x17, a - 0x17);
                        ext_8008C074(BU32(s0 + 8), 0, 0, 0, s0 + 0x14, 0, 0);
                    }
                }
            }
        }
        if (free_seg) {
            ext_8008D0C0(BU32(s0 + 8));
            ext_800AFA84_pool_free(0x80396B80u, s0);
        }
        s0 = nx;
    }

    s0 = BU32(0x80395EF8u);
    while (s0 != 0) {
        u32 nx = BU32(s0);
        u32 v1 = BU32(s0 + 8);
        f32 f0;
        if (v1 & 0x1000u) {
            WU32(s0 + 8, v1 & ~0x1000u);
            ext_800AFA84_pool_free(0x80395EE8u, s0);
            s0 = nx;
            continue;
        }
        f0 = BF32(s0 + 0xC);
        if (0.0f <= f0) {
            f32 rise;
            WF32(s0 + 0xC, f0 - dt());
            if ((v1 & 0x2000u) || !(v1 & 0x10u)) { s0 = nx; continue; }
            {
                f32 x = BF32(s0 + 0x10), y = BF32(s0 + 0x14), z = BF32(s0 + 0x18);
                WF32(s0 + 0x28, x); WF32(s0 + 0x34, x);
                WF32(s0 + 0x2C, y); WF32(s0 + 0x38, y);
                WF32(s0 + 0x30, z); WF32(s0 + 0x3C, z);
            }
            if (v1 & 1u) rise = 0.75f;
            else if (v1 & 2u) rise = 0.5f;
            else if (v1 & 4u) rise = BF32(0x80394DA0u);
            else rise = BF32(0x80394D9Cu);
            WF32(s0 + 0x2C, BF32(s0 + 0x2C) - rise);
            WF32(s0 + 0x38, BF32(s0 + 0x38) + rise);
            s0 = nx;
            continue;
        }
        if (!(v1 & 0x10u)) { s0 = nx; continue; }
        if (!(v1 & 0x2000u)) WU32(s0 + 8, v1 | 0x2000u);
        if (BS16(0x8014A108u) < 3) WF32(s0 + 0xC, BF32(0x80394D98u));
        else WF32(s0 + 0xC, BF32(0x80394DA4u));
        WU32(s0 + 8, BU32(s0 + 8) & 0xFFFFFFEFu);
        {
            u32 seg = ext_8008E3C0_pool_alloc(0x80396B80u), q, h, tab = 0x80394394u;
            f32 sz;
            int row;
            if (seg == 0) { s0 = nx; continue; }
            v1 = BU32(s0 + 8);
            if (v1 & 1u)      { WF32(seg + 0xC, 0.75f); sz = 0.75f; row = 0; }
            else if (v1 & 2u) { WF32(seg + 0xC, 0.5f);  sz = 0.5f;  row = 1; }
            else if (v1 & 4u) { WF32(seg + 0xC, 0.25f); sz = BF32(0x80394DA0u); row = 2; }
            else              { WF32(seg + 0xC, BF32(0x80394DA8u)); sz = BF32(0x80394D9Cu); row = 3; }
            WU8(seg + 0x14, BU8(tab + (u32)row * 4u + 0));
            WU8(seg + 0x15, BU8(tab + (u32)row * 4u + 1));
            WU8(seg + 0x16, BU8(tab + (u32)row * 4u + 2));
            WU8(seg + 0x17, BU8(tab + (u32)row * 4u + 3));
            if (!(BS16(0x8014A108u) < 3)) WF32(seg + 0xC, BF32(seg + 0xC) * 0.5f);
            if (BU32(s0 + 8) & 8u) WF32(seg + 0x10, 0.0f);
            else WF32(seg + 0x10, BF32(0x80394D98u));
            WU32(seg + 0x18, s0);
            q = bx_scratch_alloc(48);
            WF32(q + 0x00, BF32(s0 + 0x28)); WF32(q + 0x04, BF32(s0 + 0x2C)); WF32(q + 0x08, BF32(s0 + 0x30));
            WF32(q + 0x0C, BF32(s0 + 0x34)); WF32(q + 0x10, BF32(s0 + 0x38)); WF32(q + 0x14, BF32(s0 + 0x3C));
            WF32(q + 0x18, BF32(s0 + 0x10)); WF32(q + 0x1C, BF32(s0 + 0x14) + sz); WF32(q + 0x20, BF32(s0 + 0x18));
            WF32(q + 0x24, BF32(s0 + 0x10)); WF32(q + 0x28, BF32(s0 + 0x14) - sz); WF32(q + 0x2C, BF32(s0 + 0x18));
            h = ext_800A78BC(4, q, 0, seg + 0x14, 0x120F, 0);
            WU32(seg + 8, h);
            if (h != 0) {
                WF32(s0 + 0x34, BF32(q + 0x18)); WF32(s0 + 0x38, BF32(q + 0x1C)); WF32(s0 + 0x3C, BF32(q + 0x20));
                WF32(s0 + 0x28, BF32(q + 0x24)); WF32(s0 + 0x2C, BF32(q + 0x28));
                WF32(s0 + 0x1C, BF32(s0 + 0x10)); WF32(s0 + 0x20, BF32(s0 + 0x14)); WF32(s0 + 0x24, BF32(s0 + 0x18));
                WF32(s0 + 0x30, BF32(q + 0x2C));
            } else {
                ext_800AFA84_pool_free(0x80396B80u, seg);
            }
        }
        s0 = nx;
    }
}

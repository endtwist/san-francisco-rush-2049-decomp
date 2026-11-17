/*
 * battle_main — battle object handlers that live in the main image: pickups and mines.
 *
 * b_8010D3C0_pickup is the pickup object handler (0x70-byte records, e.g. the 16
 * battle pickups): untouched it only bumps a counter and updates the model; touched it
 * gives the toucher a weapon by type (350 to 360: weapons 0 to 7 with ammo 20, 100,
 * 20, 3, 3, 5, 20, 5; 353 health 800; 354 armour; 359 shield bubble), after the
 * feedback call. b_8010C7F4_mine_trigger is the contact-mine trigger on an object.
 * b_80390D38_health_respawn and b_80390B10_shield_respawn respawn the health and shield
 * pickups after a random delay. b_80390F60_pickups_frame is the per-frame pickup and armour
 * pass (called after battle_frame in battle mode) and b_8039133C_pickup_setup builds the
 * pickup table from the object list entries flagged 0x20.
 *
 * ROM: 0x8010D3C0 (704 bytes)  b_8010D3C0_pickup
 * ROM: 0x8010C7F4 (384 bytes)  b_8010C7F4_mine_trigger
 * ROM: 0x80390D38 (552 bytes)  b_80390D38_health_respawn
 * ROM: 0x80390B10 (552 bytes)  b_80390B10_shield_respawn
 * ROM: 0x80390F60 (988 bytes)  b_80390F60_pickups_frame
 * ROM: 0x8039133C (340 bytes)  b_8039133C_pickup_setup
 */
#include "battle.h"
#include "bx_ext.h"
#include <math.h>

/* ------------------------------------------------------------------------
 * 0x8010D3C0, 704 B, hand. Pickup object handler (object a0, 0x70-byte
 * records, e.g. the 16 battle pickups at 0x8014D280 in Battle 1):
 *   +0x04 u8 flags (4 = touched this frame), +0x0C model handle, +0x10 s16
 *   feedback index, +0x38 f32[3] position, +0x50 s16 type 350..360,
 *   +0x5C s8 toucher player.
 * Untouched: bump 0x80391490, flags = (flags & ~2) | 0x20, model 0x8008AE8C.
 * Touched: clear 2|4; a player with +0xE8 & 0x10 only marks flag 2; else
 * feedback 0x800FEA00(0x8011754C[idx*12], player, pos, 2) and by type:
 *   350/351/352/355/356/357/358/360 -> weapon 0/1/2/3/4/5/6/7 with ammo
 *   0x80121D60[w] (20,100,20,3,3,5,20,5; same weapon adds ammo),
 *   353 health = 800, 354 armour (+0x38C|1, 30 s, +0x3A1 0xFF, 0.666667),
 *   359 shield bubble (+0x38C|0xA, phase timers 0.0333/0.05), other ->
 *   weapon 1; weapon 5 (boost) raises the car's top speed by 3.0 from the
 *   per-model table 0x8011F844 (cf. restore in 0x8038FCE0).
 * Validation: cases D3C0_*.
 * ------------------------------------------------------------------------ */
void b_8010D3C0_pickup(u32 obj)
{
    u32 v1 = BU8(obj + 4);
    s32 p, kind, ammo;
    u32 pl, car;

    if (!(v1 & 4u)) {
        u32 t9;
        b_80391490_counter_inc();
        t9 = BU8(obj + 4);
        WU8(obj + 4, t9 & 0xFFFDu);
        ext_8008AE8C(BU32(obj + 0xC), 0, 0xF);
        WU8(obj + 4, (t9 & 0xFFFDu) | 0x20u);
        return;
    }
    p = BS8(obj + 0x5C);
    pl = player_addr(p);
    WU8(obj + 4, v1 & 0xFFFFFFF9u);
    car = car_addr(p);
    if (BU32(pl + 0xE8) & 0x10u) {
        WU8(obj + 4, (v1 & 0xFFFFFFF9u) | 2u);
        return;
    }
    ext_800FEA00(BU32(0x8011754Cu + (u32)(BS16(obj + 0x10) * 48)), p, obj + 0x38, 2);
    switch (BS16(obj + 0x50) - 350) {
    case 0:  kind = 0; ammo = BS32(0x80121D60u); break;
    case 1:  kind = 1; ammo = BS32(0x80121D64u); break;
    case 2:  kind = 2; ammo = BS32(0x80121D68u); break;
    case 3:  WU16(pl + PL_HEALTH, 0x320); return;
    case 4:
        WU32(pl + PL_FLAGS, BU32(pl + PL_FLAGS) | 1u);
        WU8(pl + PL_3A2, 1);
        WF32(pl + 0x390, 30.0f);
        WU8(pl + 0x3A1, 0xFF);
        WF32(pl + 0x3A8, BF32(0x80124984u));
        return;
    case 5:  kind = 3; ammo = BS32(0x80121D6Cu); break;
    case 6:  kind = 4; ammo = BS32(0x80121D70u); break;
    case 7:  kind = 5; ammo = BS32(0x80121D74u); break;
    case 8:  kind = 6; ammo = BS32(0x80121D78u); break;
    case 9:
        WU32(pl + PL_FLAGS, BU32(pl + PL_FLAGS) | 0xAu);
        WF32(pl + 0x394, BF32(0x80124988u));
        WF32(pl + 0x39C, 0.0f);
        WF32(pl + 0x398, BF32(0x8012498Cu));
        return;
    case 10: kind = 7; ammo = BS32(0x80121D7Cu); break;
    default: kind = 1; ammo = BS32(0x80121D64u); break;
    }
    if (kind == BS8(pl + PL_WEAPON)) {
        WU8(pl + PL_AMMO, (u32)(BS8(pl + PL_AMMO) + ammo));
    } else {
        WU8(pl + PL_WEAPON, (u32)kind);
        WU8(pl + PL_AMMO, (u32)ammo);
    }
    if (kind == 5) {
        u32 v = 0x8011F844u + BU8(car + 8) * 16u;
        f32 f0 = BF32(v) + 3.0f, f2, f14;
        WF32(car + 0x108, f0);
        WF32(car + 0xFC, f0);
        f2 = BF32(v + 4);
        f14 = f2 < f0 ? BF32(car + 0xFC) : f2;
        WF32(car + 0x654, sqrtf((f14 * f14 + BF32(v + 8) * BF32(v + 8)) + BF32(v + 0xC) * BF32(v + 0xC)));
    }
}

/* ------------------------------------------------------------------------
 * 0x8010C7F4, 384 B, hand. Contact-mine trigger on object a0 (+0x5C victim
 * player, +0x65 owner player, +0x44 f32[3] blast point): victim with a dead
 * car is ignored; a kind-5 (shield) victim takes 280 if the blast is in front
 * (local z >= 0 after 0x800A61B0 with its frame), else 800; others take 800
 * (0x8038D3A4 from the owner). Then clears object flag 2 and plays the
 * 0x800FEA00 feedback. Validation: cases C7F4_*.
 * ------------------------------------------------------------------------ */
void b_8010C7F4_mine_trigger(u32 obj)
{
    s32 v = BS8(obj + 0x5C);
    u32 pl;
    if (BS8(car_addr(v) + CAR_DEAD) != 0) return;
    pl = player_addr(v);
    if (BS8(pl + PL_WEAPON) == 5) {
        u32 rel = bx_scratch_alloc(12), out = bx_scratch_alloc(12);
        WF32(rel + 0, BF32(obj + 0x44) - BF32(pl + 8));
        WF32(rel + 4, BF32(obj + 0x48) - BF32(pl + 12));
        WF32(rel + 8, BF32(obj + 0x4C) - BF32(pl + 16));
        ext_800A61B0(rel, out, pl + PL_MTX);
        if (0.0f <= BF32(out + 8))
            b_8038D3A4_apply_damage(player_addr(BS8(obj + 0x65)), pl, 0x118);
        else
            b_8038D3A4_apply_damage(player_addr(BS8(obj + 0x65)), pl, 0x320);
    } else {
        b_8038D3A4_apply_damage(player_addr(BS8(obj + 0x65)), pl, 0x320);
    }
    WU8(obj + 4, BU8(obj + 4) & 0xFFFDu);
    ext_800FEA00(BU32(0x8011754Cu + (u32)(BS16(obj + 0x10) * 48)), BS8(obj + 0x5C), obj + 0x38, 2);
}

/* ------------------------------------------------------------------------
 * Pickup respawn managers (image B). Table 0x80399AE0: +0 s8 slot count,
 * +1/+2/+3 s8 current slot (health / shield / armour), +4/+0xC/+8 f32 timers
 * (-2.0 = waiting for the current pickup to be taken), +0x10 -> slot array
 * (8 B: +0 object, +4 s16 tag, +6 s16 eligible-for-type flag).
 * When the live pickup's object loses flag 2 (taken), the timer restarts at
 * rand(A)+B and the slot tags are rotated; when the timer runs out a random
 * eligible slot (tag != marker, +6 == 1, linear probe from rand(count)) gets
 * the pickup: object flag 2, type +0x50, model 0x80090770 + 0x8008B0D8.
 * ------------------------------------------------------------------------ */
#define PICKTAB 0x80399AE0u

static void pickup_respawn(u32 timer_off, u32 slot_off, s32 marker, u32 type, u32 model_addr,
                           f32 rnd, f32 base)
{
    f32 f0 = BF32(PICKTAB + timer_off);
    if (-2.0f == f0) {
        u32 obj = BU32(BU32(PICKTAB + 0x10) + (u32)(BS8(PICKTAB + slot_off) * 8));
        s32 n, v1;
        u32 s0;
        if (BU8(obj + 4) & 2u) return;
        WF32(PICKTAB + timer_off, ext_8008B2E4(rnd) + base);
        n = BS8(PICKTAB);
        for (v1 = 0, s0 = 0; v1 < n; s0 += 8) {
            u32 e;
            v1++;
            e = BU32(PICKTAB + 0x10) + s0;
            if (BS16(e + 4) == marker) { WU16(e + 4, 1); n = BS8(PICKTAB); }
        }
        WU16(BU32(PICKTAB + 0x10) + (u32)(BS8(PICKTAB + slot_off) * 8) + 4, (u32)marker);
        WU16(BU32(PICKTAB + 0x10) + (u32)(BS8(PICKTAB + slot_off) * 8) + 6, 1);
        return;
    }
    WF32(PICKTAB + timer_off, f0 - BF32(0x8002EB94u));
    if (!(BF32(PICKTAB + timer_off) < 0.0f)) return;
    {
        s32 v1 = trunc_w(ext_8008B2E4((f32)BS8(PICKTAB)));
        u32 a3 = BU32(PICKTAB + 0x10), s0, o;
        for (;;) {
            u32 e = a3 + (u32)(v1 * 8);
            if (BS16(e + 6) == 1 && BS16(e + 4) != marker) break;
            v1++;
            if (!(v1 < BS8(PICKTAB))) v1 = 0;
        }
        s0 = (u32)(v1 * 8);
        WU8(PICKTAB + slot_off, (u32)v1);
        WU16(a3 + s0 + 4, 1);
        WU16(BU32(PICKTAB + 0x10) + s0 + 6, (u32)marker);
        o = BU32(BU32(PICKTAB + 0x10) + s0);
        WU8(o + 4, BU8(o + 4) | 2u);
        WU16(BU32(BU32(PICKTAB + 0x10) + s0) + 0x50, type);
        ext_80090770(BS16(BU32(BU32(PICKTAB + 0x10) + s0) + 0xE), BU16(model_addr));
        ext_8008B0D8(BU32(BU32(BU32(PICKTAB + 0x10) + s0) + 0xC), 0, 0xF);
        WF32(PICKTAB + timer_off, -2.0f);
    }
}

/* 0x80390D38, 552 B, hand: health pickup (type 353), rand(10)+5 s, marker 4,
 * model id BU16 0x80142A82. Validation: cases 90D38_*. */
void b_80390D38_health_respawn(void) { pickup_respawn(4, 1, 4, 0x161, 0x80142A82u, 10.0f, 5.0f); }

/* 0x80390B10, 552 B, hand: shield pickup (type 359), rand(60)+90 s, marker 3,
 * model id BU16 0x80142A8E. Validation: cases 90B10_*. */
void b_80390B10_shield_respawn(void) { pickup_respawn(0xC, 2, 3, 0x167, 0x80142A8Eu, 60.0f, 90.0f); }

/* ------------------------------------------------------------------------
 * 0x80390F60, 988 B, hand. Battle pickup/armour pass (called from
 * 0x800FAA1C right after 0x8038FCE0 when gm == 6): health + shield respawn,
 * then for each of s16 0x8014A108 players with armour (+0x38C bit 0) the
 * flash state +0x3A2 (1 fade-in: alpha +0x3A1 -= 8 down to 0x10 -> 3;
 * 3 steady: alpha = 0x803942B8[+0x3A0]; other: fade-out +8 up to 0xFF, then
 * clear armour) on timer +0x3A8; +0x3A0 counts down; then armour pickup
 * respawn (type 354, rand(60)+90 s, marker 2, model BU16 0x80142A84).
 * Validation: cases 90F60_*.
 * ------------------------------------------------------------------------ */
void b_80390F60_pickups_frame(void)
{
    u32 tab = bx_scratch_alloc(8), pl = PLAYER_ARRAY;
    s32 i;
    b_80390D38_health_respawn();
    b_80390B10_shield_respawn();
    WU32(tab, BU32(0x803942B8u));
    WU32(tab + 4, BU32(0x803942BCu));
    for (i = 0; i < BS16(0x8014A108u); i++, pl += PLAYER_SIZE) {
        s32 v1;
        if (BU32(pl + PL_FLAGS) & 1u) {
            v1 = BS8(pl + PL_3A2);
            if (v1 == 3) {
                WU8(pl + 0x3A1, BU8(tab + (u32)BS8(pl + PL_3A0)));
            } else if (v1 == 1) {
                f32 t = BF32(pl + 0x3A8);
                WU8(pl + PL_3A0, 0);
                if (0.0f < t) {
                    u32 a = BU8(pl + 0x3A1) - 8u;
                    WU8(pl + 0x3A1, a);
                    if ((a & 0xFFu) < 0x11) { WU8(pl + 0x3A1, 0x10); WU8(pl + PL_3A2, 3); }
                    WF32(pl + 0x3A8, BF32(pl + 0x3A8) - BF32(0x8002EB94u));
                } else {
                    WU8(pl + PL_3A2, 3);
                }
            } else {
                f32 t = BF32(pl + 0x3A8);
                WU8(pl + PL_3A0, 0);
                if (0.0f < t) {
                    s32 a = BU8(pl + 0x3A1) + 8;
                    WU8(pl + 0x3A1, a < 0x100 ? (u32)a : 0xFFu);
                    WF32(pl + 0x3A8, BF32(pl + 0x3A8) - BF32(0x8002EB94u));
                } else {
                    u32 f = BU32(pl + PL_FLAGS);
                    WU8(pl + PL_3A2, 0);
                    WU32(pl + PL_FLAGS, f & 0xFFFFFFFEu);
                }
            }
        }
        v1 = BS8(pl + PL_3A0);
        if (v1 > 0) WU8(pl + PL_3A0, (u32)(v1 - 1));
    }
    pickup_respawn(8, 3, 2, 0x162, 0x80142A84u, 60.0f, 90.0f);
}

/* ------------------------------------------------------------------------
 * 0x8039133C, 340 B, hand. Pickup table setup (game caller 0x800B3350):
 * a0 == 0 allocates the slot array (0x80097470(0, count*8)) into
 * 0x80399AF0; every object on list 0x80143FD8 with flag 0x20 becomes a slot
 * {obj, 1, 1}; first respawn timers: health rand(10)+5, armour/shield
 * rand(45)+15, and one of armour (+8) / shield (+0xC) gets +45 by a coin
 * flip (rand(1) > 0.5 -> shield). Validation: cases 9133C_*.
 * ------------------------------------------------------------------------ */
void b_8039133C_pickup_setup(s32 keep_array)
{
    u32 o;
    s32 n = 0;
    if (keep_array == 0)
        WU32(PICKTAB + 0x10, ext_80097470_alloc(0, (u32)(BS8(PICKTAB) * 8)));
    for (o = BU32(0x80143FD8u); o != 0; o = BU32(o)) {
        if (BU8(o + 4) & 0x20u) {
            u32 off = (u32)(n * 8);
            n++;
            WU32(BU32(PICKTAB + 0x10) + off, o);
            WU16(BU32(PICKTAB + 0x10) + off + 4, 1);
            WU16(BU32(PICKTAB + 0x10) + off + 6, 1);
        }
    }
    WF32(PICKTAB + 4, ext_8008B2E4(10.0f) + 5.0f);
    WF32(PICKTAB + 8, ext_8008B2E4(45.0f) + 15.0f);
    WF32(PICKTAB + 0xC, ext_8008B2E4(45.0f) + 15.0f);
    if (0.5f < ext_8008B2E4(1.0f)) WF32(PICKTAB + 0xC, BF32(PICKTAB + 0xC) + 45.0f);
    else WF32(PICKTAB + 8, BF32(PICKTAB + 8) + 45.0f);
}

/*
 * unlocks — progression unlocks: which tracks, cars, circuits and parts each player has.
 *
 * Hand-written version working on the RDRAM mirror. unl_recompute (ROM 0x800F2A28, 2728 bytes) rebuilds every per-player
 * array from the loaded profile records and the ALL CARS / ALL TRACKS / ALL PARTS cheat values: cars 6..12 from coin counts
 * (race and stunt coins, via unl_bitcount), transmissions, engines, tires and frames from total race miles (sum of the twelve
 * track mileages / 10), tracks 15..18 and 10..13 from stunt and battle points, circuits and TRACK5/TRACK6 from the circuit
 * placings or the session flags. With the cheat on and no expansion pak the circuit-2 clear lands on the slot after the last
 * player, as in the ROM. unl_snapshot copies the arrays before a race and unl_diff_new flags players whose arrays changed
 * (the pieces of the results flow 0x800F5F90). unl_name_cheat switches on the cheats when a profile carries the developer name
 * string at 0x801211CC. The query functions read one flag or ask whether any active player has it.
 *
 * ROM: 0x800B78A4 (76 bytes)  unl_bitcount
 * ROM: 0x800A1910 (300 bytes)  unl_memcmp (unsigned byte difference)
 * ROM: 0x800F2A28 (2728 bytes)  unl_recompute
 * ROM: 0x800F7564 (76 bytes)  unl_any_circuit
 * ROM: 0x800F7644 (88 bytes)  unl_any_track
 * ROM: 0x800F75B0 .. 0x800F7620  unl_frame_unlocked, unl_tire_unlocked, unl_trans_unlocked, unl_engine_unlocked, unl_car_unlocked
 * ROM: 0x800F6040 .. 0x800F60E4  unl_snapshot (part of 0x800F5F90)
 * ROM: 0x800F6234 .. 0x800F63F0  unl_diff_new (part of 0x800F5F90)
 * ROM: 0x800CCFC8 .. 0x800CD01C  unl_name_cheat (part of 0x800CCEFC)
 */
#include "unlocks.h"
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
s32 pp_unl_any_track(s32 idx);
s32 pp_unl_any_circuit(s32 field);

UnlCallFn unl_call;

static s16 nplayers(void) { return gc_rs16(UNL_NPLAYERS); }

/* slot+0x48 -> X; *X -> Y; *(Y+0x2C) -> Z (profile handle). */
static u32 handle_z(s32 p)
{
    u32 x = gc_r32(UNL_SLOT_BASE + (u32)p * UNL_SLOT_STRIDE + UNL_SLOT_HANDLE);
    u32 y = gc_r32(x);
    return gc_r32(y + 0x2C);
}

u32 unl_profile(s32 p)
{
    u32 z = handle_z(p);
    return z ? gc_r32(z) : 0;
}

/* bitcount — 0x800B78A4 (76 B). Counts set bits of `value`, looking at at
 * most (nbits & 0xFF) low bits; stops early when the value becomes 0. */
s32 unl_bitcount(u32 value, u32 nbits)
{
    u32 n = nbits & 0xFFu;
    s32 c = 0;
    while (n != 0 && value != 0) {
        if (value & 1u) c++;
        n = (n - 1u) & 0xFFu;
        value >>= 1;
    }
    return c;
}

/* memcmp — 0x800A1910. Unsigned byte difference of the first mismatch, 0 if
 * the n bytes are equal (only "nonzero" is used by the callers here). */
s32 unl_memcmp(u32 a, u32 b, u32 n)
{
    for (u32 i = 0; i < n; i++) {
        u8 x = gc_r8(a + i), y = gc_r8(b + i);
        if (x != y) return x - y;
    }
    return 0;
}

/* ---- unl_recompute — 0x800F2A28 (2728 B) ----------------------------------
 * Rebuilds every per-player unlock array from the loaded profile records and
 * the ALL CARS / ALL TRACKS / ALL PARTS cheat values. Called once per race
 * from the results flow (0x800F5F90), between the before/after snapshots that
 * drive the "CONGRATULATIONS! YOU JUST UNLOCKED:" screen. */
void unl_recompute(void)
{
    s32 n, p;

    /* --- cars (13 per player) --- */
    if (gc_rs16(UNL_CHEAT_ALLCARS) == 1) {
        n = nplayers();
        for (p = 0; p < n; p++)
            for (s32 i = 0; i < 13; i++) gc_w8(UNL_CARS + (u32)p * 13u + (u32)i, 1);
    } else {
        n = nplayers();
        for (p = 0; p < n; p++) {
            u32 z = handle_z(p);
            if (z == 0) continue;
            for (s32 i = 0; i < 13; i++) gc_w8(UNL_CARS + (u32)p * 13u + (u32)i, i < 6 ? 1 : 0);
            s32 race_lo = 0, race_hi = 0, stunt_lo = 0, stunt_hi = 0;
            for (u32 t = 0; t < 6; t++) {
                u16 h = gc_r16(gc_r32(handle_z(p)) + UNL_PR_RACE_COINS + t * 0x60u);
                race_lo += unl_bitcount(h & 0xFFu, 16);
                race_hi += unl_bitcount(h & 0xFF00u, 16);
            }
            for (u32 t = 0; t < 4; t++) {
                u16 h = gc_r16(gc_r32(handle_z(p)) + UNL_PR_STUNT_COINS + t * 0x40u);
                stunt_lo += unl_bitcount(h & 0xFFu, 16);
                stunt_hi += unl_bitcount(h & 0xFF00u, 16);
            }
            u32 c = UNL_CARS + (u32)p * 13u;
            if (race_lo >= 48)  gc_w8(c + 6, 1);
            if (race_hi >= 24)  gc_w8(c + 7, 1);
            if (race_hi >= 36)  gc_w8(c + 8, 1);
            if (stunt_lo >= 32) gc_w8(c + 9, 1);
            if (stunt_hi >= 16) gc_w8(c + 10, 1);
            if (stunt_hi >= 24) gc_w8(c + 11, 1);
            if (race_lo >= 48 && race_hi >= 48 && stunt_lo >= 32 && stunt_hi >= 32)
                gc_w8(c + 12, 1);
            n = nplayers();                  /* re-read each pass (lh at 0x800F2D14) */
        }
    }

    /* --- parts: transmissions 8, engines 9, tires 5, frames 6 --- */
    if (gc_rs16(UNL_CHEAT_ALLPARTS) == 1) {
        for (p = 0; p < n; p++) {
            if (handle_z(p) == 0) continue;
            for (s32 i = 0; i < 8; i++) gc_w8(UNL_TRANS + (u32)p * 8u + (u32)i, i == 6 || i == 7 ? 0 : 1);
            for (s32 i = 0; i < 9; i++) gc_w8(UNL_ENGINES + (u32)p * 9u + (u32)i, 1);
            for (s32 i = 0; i < 5; i++) gc_w8(UNL_TIRES + (u32)p * 5u + (u32)i, 1);
            for (s32 i = 0; i < 6; i++) gc_w8(UNL_FRAMES + (u32)p * 6u + (u32)i, 1);
        }
    } else {
        for (p = 0; p < n; p++) {
            u32 z = handle_z(p);
            if (z == 0) continue;
            u32 r = gc_r32(z);
            s32 sum = 0;
            for (u32 k = 0; k < 12; k++)
                sum = (s32)((u32)sum + gc_r32(r + UNL_PR_RACE_MILES + k * 0x60u));
            s32 m = sum / 10;                /* div + mflo: truncation */
            u32 tr = UNL_TRANS + (u32)p * 8u, en = UNL_ENGINES + (u32)p * 9u;
            u32 ti = UNL_TIRES + (u32)p * 5u, fr = UNL_FRAMES + (u32)p * 6u;
            gc_w8(tr + 0, 1); gc_w8(tr + 1, 1);
            gc_w8(tr + 2, m >= 200); gc_w8(tr + 3, m >= 200);
            gc_w8(tr + 4, m >= 500); gc_w8(tr + 5, m >= 500);
            gc_w8(tr + 6, 0); gc_w8(tr + 7, 0);
            gc_w8(en + 0, 1); gc_w8(en + 1, 1); gc_w8(en + 2, 1);
            gc_w8(en + 3, m >= 250); gc_w8(en + 4, m >= 500); gc_w8(en + 5, m >= 800);
            gc_w8(en + 6, m >= 1200); gc_w8(en + 7, m >= 1600); gc_w8(en + 8, m >= 2000);
            gc_w8(ti + 0, 1); gc_w8(ti + 1, m >= 300); gc_w8(ti + 2, m >= 1200);
            gc_w8(ti + 3, m >= 100); gc_w8(ti + 4, m >= 600);
            gc_w8(fr + 0, 1); gc_w8(fr + 1, 1); gc_w8(fr + 2, 1);
            gc_w8(fr + 3, m >= 150); gc_w8(fr + 4, m >= 400); gc_w8(fr + 5, m >= 700);
        }
    }

    /* --- tracks (19 per player) --- */
    s16 all_tracks = gc_rs16(UNL_CHEAT_ALLTRACKS);
    if (all_tracks == 1) {
        for (p = 0; p < n; p++)
            for (s32 i = 0; i < 19; i++) gc_w8(UNL_TRACKS + (u32)p * 19u + (u32)i, 1);
    } else {
        for (p = 0; p < n; p++) {
            u32 t = UNL_TRACKS + (u32)p * 19u;
            for (s32 i = 0; i < 19; i++) gc_w8(t + (u32)i, 0);
            /* always open: TRACK1-4, STUNT1, DM1-4 */
            gc_w8(t + 0, 1); gc_w8(t + 1, 1); gc_w8(t + 2, 1); gc_w8(t + 3, 1);
            gc_w8(t + 14, 1);
            gc_w8(t + 6, 1); gc_w8(t + 7, 1); gc_w8(t + 8, 1); gc_w8(t + 9, 1);
            u32 z = handle_z(p);
            if (z == 0) continue;
            u32 r = gc_r32(z);
            s32 stunt = (s32)(gc_r32(r + 0x518) + gc_r32(r + 0x558) + gc_r32(r + 0x598) + gc_r32(r + 0x5D8));
            s32 battle = 0;
            for (u32 k = 0; k < 8; k++) battle += gc_r16(r + UNL_PR_BATTLE_POINTS + k * 0x0Cu);
            gc_w8(t + 15, stunt >= 100000);
            gc_w8(t + 16, stunt >= 250000);
            gc_w8(t + 17, stunt >= 500000);
            gc_w8(t + 18, stunt >= 1000000);
            gc_w8(t + 10, battle >= 100);
            gc_w8(t + 11, battle >= 250);
            gc_w8(t + 12, battle >= 500);
            gc_w8(t + 13, battle >= 1000);
        }
    }

    /* --- circuits (4 per player) + circuit-gated TRACK5/TRACK6 --- */
    if (all_tracks == 1) {
        p = 0;
        for (; p < n; p++)
            for (s32 i = 0; i < 4; i++) gc_w8(UNL_CIRCUITS + (u32)p * 4u + (u32)i, 1);
        /* ROM quirk: applied once after the loop, to index [n][2] (p == n),
         * not inside it: without the expansion pak circuit 2 stays locked
         * only for a non-existent player slot. */
        if (gc_rs8(UNL_EXPANSION) == 0) gc_w8(UNL_CIRCUITS + (u32)p * 4u + 2u, 0);
    } else {
        for (p = 0; p < n; p++) {
            u32 z = handle_z(p);
            if (z == 0) continue;
            u32 r = gc_r32(z);
            s8 exp = gc_rs8(UNL_EXPANSION);
            u32 c = UNL_CIRCUITS + (u32)p * 4u, t = UNL_TRACKS + (u32)p * 19u;
            for (s32 i = 0; i < 4; i++) gc_w8(c + (u32)i, 0);
            gc_w8(c + 0, 1);
            if (gc_r16(r + 0x68A) || gc_r16(r + 0x68C) || gc_r16(r + 0x68E) || gc_rs8(UNL_CIRC_SESSION + 1)) {
                gc_w8(c + 1, 1);
                gc_w8(t + 4, 1);
            }
            if (exp != 0) {
                if (gc_r16(r + 0x6A6) || gc_r16(r + 0x6A8) || gc_r16(r + 0x6AA) || gc_rs8(UNL_CIRC_SESSION + 2)) {
                    gc_w8(c + 2, 1);
                    gc_w8(t + 5, 1);
                }
                if (gc_r16(r + 0x6C2) || gc_r16(r + 0x6C4) || gc_r16(r + 0x6C6) || gc_rs8(UNL_CIRC_SESSION + 3))
                    gc_w8(c + 3, 1);
            } else {
                /* no expansion pak: circuit 1 placings open circuit 3 directly */
                if (gc_r16(r + 0x6A6) || gc_r16(r + 0x6A8) || gc_r16(r + 0x6AA) || gc_rs8(UNL_CIRC_SESSION + 3))
                    gc_w8(c + 3, 1);
            }
        }
    }
}

/* ---- queries ------------------------------------------------------------- */
/* 0x800F7564 (76 B): any active player has circuit `item` */
s32 pp_unl_any_circuit(s32 item)
{
    s32 r = 0, n = nplayers();
    for (s32 p = 0; p < n; p++)
        if (gc_rs8(UNL_CIRCUITS + (u32)p * 4u + (u32)item)) r = 1;
    return r;
}
/* 0x800F7644 (88 B): any active player has track `item` (0..18) */
s32 pp_unl_any_track(s32 item)
{
    s32 r = 0, n = nplayers();
    for (s32 p = 0; p < n; p++)
        if (gc_rs8(UNL_TRACKS + (u32)p * 19u + (u32)item)) r = 1;
    return r;
}
s32 unl_frame_unlocked(s32 p, s32 i)  { return gc_rs8(UNL_FRAMES  + (u32)(p * 6 + i)); }   /* 0x800F75B0 */
s32 unl_tire_unlocked(s32 p, s32 i)   { return gc_rs8(UNL_TIRES   + (u32)(p * 5 + i)); }   /* 0x800F75D0 */
s32 unl_trans_unlocked(s32 p, s32 i)  { return gc_rs8(UNL_TRANS   + (u32)(p * 8 + i)); }   /* 0x800F75EC */
s32 unl_engine_unlocked(s32 p, s32 i) { return gc_rs8(UNL_ENGINES + (u32)(p * 9 + i)); }   /* 0x800F7604 */
s32 unl_car_unlocked(s32 p, s32 i)    { return gc_rs8(UNL_CARS    + (u32)(p * 13 + i)); }  /* 0x800F7620 */

/* ---- results-flow pieces of 0x800F5F90 ----------------------------------- */
/* 0x800F6040..0x800F60E4: copy the arrays to the "before" snapshot. Sizes
 * cover 4 players (19*4=0x4C, 13*4=0x34, ...). */
void unl_snapshot(void)
{
    static const u32 tab[7][3] = {
        { UNL_OLD_TRACKS, UNL_TRACKS, 0x4C },   { UNL_OLD_CARS, UNL_CARS, 0x34 },
        { UNL_OLD_CIRCUITS, UNL_CIRCUITS, 0x10 }, { UNL_OLD_TRANS, UNL_TRANS, 0x20 },
        { UNL_OLD_ENGINES, UNL_ENGINES, 0x24 }, { UNL_OLD_TIRES, UNL_TIRES, 0x14 },
        { UNL_OLD_FRAMES, UNL_FRAMES, 0x18 },
    };
    for (int i = 0; i < 7; i++)
        for (u32 k = 0; k < tab[i][2]; k++) gc_w8(tab[i][0] + k, gc_r8(tab[i][1] + k));
}

/* 0x800F6234..0x800F63F0: after unl_recompute, flag players whose arrays
 * changed (the comparison stops at the first differing category). Returns
 * the "any new unlock" stack flag (sp+0x68) that selects the unlock screen. */
s32 unl_diff_new(void)
{
    s32 any = 0;
    for (s32 p = 0; p < nplayers(); p++) {
        u32 fl = UNL_NEW_FLAG + (u32)p;
        s32 v = unl_memcmp(UNL_OLD_TRACKS + (u32)p * 19u, UNL_TRACKS + (u32)p * 19u, 19) != 0;
        if (!v) v = unl_memcmp(UNL_OLD_CARS + (u32)p * 13u, UNL_CARS + (u32)p * 13u, 13) != 0;
        if (!v) v = unl_memcmp(UNL_OLD_CIRCUITS + (u32)p * 4u, UNL_CIRCUITS + (u32)p * 4u, 4) != 0;
        if (!v) v = unl_memcmp(UNL_OLD_TRANS + (u32)p * 8u, UNL_TRANS + (u32)p * 8u, 8) != 0;
        if (!v) v = unl_memcmp(UNL_OLD_ENGINES + (u32)p * 9u, UNL_ENGINES + (u32)p * 9u, 9) != 0;
        if (!v) v = unl_memcmp(UNL_OLD_TIRES + (u32)p * 5u, UNL_TIRES + (u32)p * 5u, 5) != 0;
        if (!v) v = unl_memcmp(UNL_OLD_FRAMES + (u32)p * 6u, UNL_FRAMES + (u32)p * 6u, 6) != 0;
        gc_w8(fl, (u8)v);
        if (gc_rs8(fl)) any = 1;
        gc_w8(UNL_NEW_AUX + (u32)p, 0);
    }
    return any;
}

/* ---- developer name backdoor: tail of 0x800CCEFC -------------------------
 * After a player note is loaded, if the player name (Y+0x14) equals the ROM
 * string at 0x801211CC ("000F1CC5 EJK"), the CHEATS menu and ALL CARS /
 * ALL TRACKS / ALL PARTS are switched on and 0x801148E4 is set. strcmp is
 * 0x8008AD04. */
void unl_name_cheat(u32 y)
{
    u32 a = y + 0x14, b = 0x801211CCu;
    for (;;) {
        u8 ca = gc_r8(a), cb = gc_r8(b);
        if (ca != cb) return;
        if (ca == 0) break;
        a++; b++;
    }
    gc_w8(UNL_CHEAT_MENU_ON, 1);
    gc_w16(UNL_CHEAT_ALLCARS, 1);
    gc_w16(UNL_CHEAT_ALLTRACKS, 1);
    gc_w16(UNL_CHEAT_ALLPARTS, 1);
    gc_w8(0x801148E4u, 1);
}

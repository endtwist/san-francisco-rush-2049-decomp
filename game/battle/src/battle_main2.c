/*
 * battle_main2 — the dropped battle bomb object handler.
 *
 * b_8010C974_bomb is the handler for a bomb dropped by a player (a0 = entity, a1 = event;
 * event 0 only releases the entity; paused does nothing). On its first call it picks the
 * owner's free slot in the 4-slot bomb table (with three bombs already placed the oldest is
 * forced to 121 s), probes the ground to orient it, creates its body object and two
 * team-coloured lights, and sets up the state bytes; later calls run the fuse and
 * explosion. `sp` is the N64 address of the ROM frame (0x188 bytes).
 *
 * ROM: 0x8010C974 (2636 bytes)  b_8010C974_bomb
 */
#include "battle.h"
#include "bx_ext.h"

/* 0x8012E700 + h*0x44: scene-object table (+0 flags, +0x3C RGBA) */
#define OBJTAB 0x8012E700u
/* sprite/texture frame address for a packed id: bank table 0x80151AE8
 * (8-B rows by id >> 10) + (id & 0x3FF) * 36 */
static u32 frame_addr(u32 id) { return BU32(0x80151AE8u + (id >> 10) * 8u) + (id & 0x3FFu) * 36u; }

/* ------------------------------------------------------------------------
 * 0x8010C974, 2,636 B, hand (handler slot 0x80118BBC of the object-type
 * table; frame 0x188). Dropped battle bomb. a0 = entity (+0xC -> object
 * record s3, s3+0x6C -> state record s4), a1 = s16 event: 0 -> 0x8009079C(
 * entity, 1) only. Paused (0x801170FC) -> nothing.
 * First call (s3+4 bit 0 clear): the owner's (s3+0x65) 4-slot bomb table
 * 0x80151528 + 20p (+0x10 count): with 3 bombs already placed the oldest
 * (largest age +0x68 > 0) is forced to 121 s; the bomb takes the first free
 * slot. Ground probe 0x800C4200(s3+0x44, sp+0x160, sp+0x13C): on a hit the
 * 3x3 at sp+0x13C becomes the orientation s3+0x14. Body object 0x8008E26C(
 * res 0x80399B2C, 0, (s16)s3+0xC, 0x2080) with white RGBA, s3+0xC/+0xE
 * objects flagged 0x2000 and coloured, frame 0x80399B00 (0x8008D870); two
 * team-coloured (0x80121D54 + 3*team) lights from res 0x80399B30 at
 * pos + 0.75*row1 and pos + row 3, scales 1.0, state bytes +0x78.. ; s3+4 |= 3.
 * Every call: blink timer +0xC += frame time 0x8002EB94; at >= 0.25 the body
 * frame toggles between 0x80399B00 and the team frame 0x80399AF8[team].
 * Two pulse rings (s2 = 0, 1; byte state +0x78+s2, scale +0x7C+4s2, timer
 * +0x70+4s2): < 0 idle; >= 45 restart; else every D_80124954 s the light's
 * matrix = orientation * scale, scale += 0.25, state += 1; from 20 the alpha
 * +0x7A+s2 drops by 8 (to >= 1); from 25 the other ring is started if idle.
 * Age +0x68 += frame time. Explodes when s3+4 lacks bit 1, has bit 2, or the
 * age exceeds 120 s: list nodes 0x80151AB8 naming s3 freed (0x800AFA84), the
 * owner slot cleared, radial damage 0x8038D798(pos, pos, owner, 400.0, 1600)
 * only if the age exceeds 120, blast effect 0x800AF06C(pos, 0, 0.4, 1), the
 * objects released (0x80090088), s3 freed to pool 0x80143FC8, 0x8009079C(
 * entity, 1). Validation: cases C974_*.
 * ------------------------------------------------------------------------ */
void b_8010C974_bomb(u32 ent, s32 ev, u32 sp)
{
    u32 s3, s4;
    s32 s2;
    WU32(sp + 0x188, ent);
    WU32(sp + 0x18C, (u32)ev);
    if ((s16)ev == 0) { ext_call4(0x8009079Cu, ent, 1, 0, 0); return; }
    if (BU32(0x801170FCu) != 0) return;
    s3 = BU32(ent + 0xC);
    s4 = BU32(s3 + 0x6C);
    if (!(BU8(s3 + 4) & 1)) {
        s32 a2 = BS8(s3 + 0x65), a1;
        u32 tab = 0x80151528u + (u32)(a2 * 20), v0;
        if (BS32(0x80151528u + (u32)a2 * 20u + 0x10) == 3) {
            f32 f0 = 0.0f;
            a1 = -1;
            if ((v0 = BU32(tab)) != 0 && 0.0f < BF32(v0 + 0x68)) { a1 = 0; f0 = BF32(v0 + 0x68); }
            if ((v0 = BU32(tab + 4)) != 0 && f0 < BF32(v0 + 0x68)) { a1 = 1; f0 = BF32(v0 + 0x68); }
            if ((v0 = BU32(tab + 8)) != 0 && f0 < BF32(v0 + 0x68)) { a1 = 2; f0 = BF32(v0 + 0x68); }
            if ((v0 = BU32(tab + 12)) != 0 && f0 < BF32(v0 + 0x68)) a1 = 3;
            if (a1 != -1) {
                WF32(BU32(tab + (u32)(a1 * 4)) + 0x68, 121.0f);
                a2 = BS8(s3 + 0x65);
            }
        }
        {
            u32 v = 0x80151528u + (u32)(a2 * 20);
            s32 v1;
            for (v1 = 0; v1 < 0x10; v1 += 4, v += 4) {
                if (BU32(v) == 0) {
                    u32 cnt;
                    WU32(v, s3);
                    cnt = 0x80151528u + (u32)BS8(s3 + 0x65) * 20u + 0x10;
                    WU32(cnt, BU32(cnt) + 1);
                    break;
                }
            }
        }
        if (ext_call4(0x800C4200u, s3 + 0x44, sp + 0x160, sp + 0x13C, 0) != 0) {
            u32 r, k;
            for (r = 0; r < 3; r++)
                for (k = 0; k < 3; k++)
                    WF32(s3 + 0x14 + r * 12 + k * 4, BF32(sp + 0x13C + r * 12 + k * 4));
        }
        WU32(s4, ext_call4(0x8008E26Cu, BU32(0x80399B2Cu), 0, (u32)(s16)BU32(s3 + 0xC), 0x2080));
        WU8(sp + 0x170, 0xFF); WU8(sp + 0x171, 0xFF); WU8(sp + 0x172, 0xFF); WU8(sp + 0x173, 0xFF);
        {
            u32 rgba = BU32(sp + 0x170), t1;
            s32 t0;
            WU32(OBJTAB + (u32)(BS16(s4 + 2) * 0x44) + 0x3C, rgba);
            t1 = BU32(s3 + 0xC);
            WU32(OBJTAB + t1 * 0x44u, BU32(OBJTAB + (u32)((s16)t1 * 0x44)) | 0x2000u);
            t0 = BS16(s3 + 0xE);
            WU32(OBJTAB + (u32)(t0 * 0x44) + 0x3C, rgba);
        }
        ext_8008D870(BS16(s4 + 2), frame_addr(BU16(0x80399B00u)), -1);
        WU16(s4 + 0x84, 0);
        WF32(s4 + 0xC, 0.0f);
        {
            u32 col = 0x80121D54u;
            WU8(sp + 0x170, BU8(col + (u32)(BS8(CAR_TEAM_TABLE + (u32)BS8(s3 + 0x65)) * 3)));
            WU8(sp + 0x171, BU8(col + (u32)(BS8(CAR_TEAM_TABLE + (u32)BS8(s3 + 0x65)) * 3) + 1));
            WU8(sp + 0x172, BU8(col + (u32)(BS8(CAR_TEAM_TABLE + (u32)BS8(s3 + 0x65)) * 3) + 2));
        }
        WU32(sp + 0x4C, s3 + 0x14);
        ext_8008D6B0_mtx_copy(s3 + 0x14, s4 + 0x10);
        ext_8008D6B0_mtx_copy(BU32(sp + 0x4C), s4 + 0x40);
        WF32(s4 + 0x34, BF32(s3 + 0x44));
        WF32(s4 + 0x38, BF32(s3 + 0x48));
        WF32(s4 + 0x3C, BF32(s3 + 0x4C));
        WF32(s4 + 0x34, BF32(s4 + 0x1C) * 0.75f + BF32(s4 + 0x34));
        WF32(s4 + 0x38, BF32(s4 + 0x20) * 0.75f + BF32(s4 + 0x38));
        WF32(s4 + 0x3C, BF32(s4 + 0x24) * 0.75f + BF32(s4 + 0x3C));
        WF32(s4 + 0x64, BF32(s3 + 0x44));
        WF32(s4 + 0x68, BF32(s3 + 0x48));
        WF32(s4 + 0x6C, BF32(s3 + 0x4C));
        WF32(s4 + 0x64, BF32(s4 + 0x4C) + BF32(s4 + 0x64));
        WF32(s4 + 0x6C, BF32(s4 + 0x54) + BF32(s4 + 0x6C));
        WF32(s4 + 0x68, BF32(s4 + 0x50) + BF32(s4 + 0x68));
        {
            u32 h = ext_call4(0x8008E26Cu, BU32(0x80399B30u), s4 + 0x10, 0xFFFFFFFFu, 0x42000u);
            WU32(s4 + 4, h);
            WU32(OBJTAB + 0x3C + h * 0x44u, BU32(sp + 0x170));
            h = ext_call4(0x8008E26Cu, BU32(0x80399B30u), s4 + 0x40, 0xFFFFFFFFu, 0x42000u);
            WU32(s4 + 8, h);
            WU32(OBJTAB + 0x3C + h * 0x44u, BU32(sp + 0x170));
        }
        WU8(s4 + 0x7A, 0xFF); WU8(s4 + 0x7B, 0xFF);
        WU8(s4 + 0x78, 0); WU8(s4 + 0x79, 0xFF);
        WF32(s4 + 0x7C, 1.0f); WF32(s4 + 0x80, 1.0f);
        WF32(s4 + 0x70, 0.0f); WF32(s4 + 0x74, 0.0f);
        ext_8008AE8C(BU32(s4 + 8), 0, 0xF);
        WU8(s3 + 4, BU8(s3 + 4) | 3u);
    }
    /* blink */
    WF32(s4 + 0xC, BF32(s4 + 0xC) + BF32(0x8002EB94u));
    if (0.25f <= BF32(s4 + 0xC)) {
        if (BS16(s4 + 0x84) != 0) {
            WU16(s4 + 0x84, 0);
            ext_8008D870(BS16(s4 + 2), frame_addr(BU16(0x80399B00u)), -1);
        } else {
            WU16(s4 + 0x84, 1);
            ext_8008D870(BS16(s4 + 2),
                         frame_addr(BU16(0x80399AF8u + (u32)(BS8(CAR_TEAM_TABLE + (u32)BS8(s3 + 0x65)) * 2))), -1);
        }
        WF32(s4 + 0xC, 0.0f);
    }
    /* two pulse rings */
    for (s2 = 0; s2 < 2; s2++) {
        u32 s1 = s4 + (u32)s2, a3 = s4 + (u32)(s2 * 4), m = s4 + (u32)(s2 * 48);
        s32 v1 = BS8(s1 + 0x78);
        f32 f0;
        if (v1 < 0) continue;
        if (!(v1 < 0x2D)) {
            WF32(a3 + 0x7C, 1.0f);
            WU8(s1 + 0x7A, 0xFF);
            WU8(OBJTAB + (u32)(BS16(a3 + 6) * 0x44) + 0x3F, 0xFF);
            WU32(sp + 0x44, a3);
            ext_8008D6B0_mtx_copy(s3 + 0x14, m + 0x10);
            WU8(s1 + 0x78, 0xFF);
            ext_8008AE8C(BU32(a3 + 4), 0, 0xF);
            continue;
        }
        f0 = BF32(a3 + 0x70);
        if (BF32(0x80124954u) <= f0) {
            u32 r, k;
            WU32(sp + 0x4C, m);
            WU32(sp + 0x44, a3);
            ext_8008D6B0_mtx_copy(s3 + 0x14, m + 0x10);
            for (r = 0; r < 3; r++)
                for (k = 0; k < 3; k++) {
                    u32 e = m + 0x10 + r * 12 + k * 4;
                    WF32(e, BF32(e) * BF32(a3 + 0x7C));
                }
            WF32(a3 + 0x70, 0.0f);
            WF32(a3 + 0x7C, BF32(a3 + 0x7C) + 0.25f);
            WU8(s1 + 0x78, (u32)(BS8(s1 + 0x78) + 1));
            f0 = BF32(a3 + 0x70);
        }
        WF32(a3 + 0x70, f0 + BF32(0x8002EB94u));
        v1 = BS8(s1 + 0x78);
        if (!(v1 < 0x14)) {
            u32 a0 = BU8(s1 + 0x7A);
            if (!((s32)a0 < 9)) { a0 = (a0 - 8) & 0xFFu; WU8(s1 + 0x7A, a0); }
            WU8(OBJTAB + (u32)(BS16(a3 + 6) * 0x44) + 0x3F, a0);
            v1 = BS8(s1 + 0x78);
        }
        if (!(v1 < 0x19)) {
            u32 o = (u32)(s2 == 0);
            if (BS8(s4 + o + 0x78) < 0) {
                WU8(s4 + o + 0x78, 0);
                ext_8008B0D8(BU32(s4 + o * 4 + 4), 0, 0xF);
            }
        }
    }
    /* age; explosion */
    WF32(s3 + 0x68, BF32(s3 + 0x68) + BF32(0x8002EB94u));
    {
        u32 fl = BU8(s3 + 4);
        if ((fl & 2) && !(fl & 4) && !(120.0f < BF32(s3 + 0x68))) return;
    }
    {
        u32 list = 0x80151AA8u, a1 = BU32(list + 0x10), pos = s3 + 0x44, v;
        s32 v1;
        while (a1 != 0) {
            u32 nx = BU32(a1);
            if (BU32(a1 + 4) == s3) { WU32(sp + 0x4C, pos); ext_800AFA84_pool_free(list, a1); }
            a1 = nx;
        }
        v = 0x80151528u + (u32)(BS8(s3 + 0x65) * 20);
        for (v1 = 0; v1 != 0x10; v1 += 4, v += 4) {
            if (BU32(v) == s3) {
                u32 cnt;
                WU32(v, 0);
                cnt = 0x80151528u + (u32)(BS8(s3 + 0x65) * 20) + 0x10;
                WU32(cnt, BU32(cnt) - 1);
                break;
            }
        }
        if (120.0f < BF32(s3 + 0x68)) {
            u32 st[1] = { 0x640 };
            WU32(sp + 0x4C, pos);
            ext_callN(0x8038D798u, pos, pos, (u32)BS8(s3 + 0x65), f2u(400.0f), 1, st);
        }
        ext_call4(0x800AF06Cu, pos, 0, 0x3ECCCCCDu, 1);
        {
            static const u32 offs[3] = { 4, 8, 0 };
            int i;
            for (i = 0; i < 3; i++) {
                s32 h = BS32(s4 + offs[i]);
                if (h != -1) {
                    ext_call4(0x80090088u, (u32)(s16)h, 0, 0, 0);
                    WU32(s4 + offs[i], 0xFFFFFFFFu);
                }
            }
        }
        WU16(s4 + 0x86, 0);
        ext_call4(0x80090088u, (u32)BS16(s3 + 0xE), 0, 0, 0);
        WU8(s3 + 4, 0);
        ext_800AFA84_pool_free(0x80143FC8u, s3);
        ext_call4(0x8009079Cu, BU32(sp + 0x188), 1, 0, 0);
    }
}

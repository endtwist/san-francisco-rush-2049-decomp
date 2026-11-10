/* gamecore/wave2/musyx/overrides/func_8001A658.c — HAND decompilation (MusyX per-voice update).
 *   function : func_8001A658   ROM addr 0x8001A658   size 2812
 *   why      : no C anywhere in the matching repo (m2c draft unusable: lwl/lwr pairs); written
 *              from the disassembly (tools/port2/musyx/mdisasm.py func_8001A658), block by block.
 *   what     : once per synth tick (callers func_8001B154 / func_80013D70):
 *              for every voice v < u8 0x8004FA18 (records 0x8004BEB8 + 0x1A0 * v):
 *                - live voice (+0x00 macro pc != 0): run the SoundMacro VM func_80023E9C,
 *                  else only if func_8001467C(v) (voice still sounding);
 *                - skip busy voices (+0xBD);
 *                - two LFOs (+0x168 phase += tick, +0x16C period) -> sine table func_8001E7BC
 *                  -> s16 at +0x170 / +0x17C;
 *                - vibrato LFO (flag 0x4000: +0x6C phase, +0x70 period -> +0x74);
 *                - two step counters (+0x48 reload, +0xB0 count, +0x40 accumulators += +0x7C);
 *                - MIDI controller tests (channel +0x4A, 0xFF = none): sustain >= 0x1F81
 *                  -> flag 0x40000000; hold pedal 0x800 / 0x2000 / 0x1000 handling;
 *                - key-off 0x20 -> 0x10 + func_800149BC; release 0x80 (not sustained)
 *                  -> func_800149DC;
 *                - +0x28 timer -= u16 +0x2C * tick (floored at 0);
 *                - volume ramp 0x20000 (+0x30 <- +0x88, +0x84 rate, +0xB4 time) and pan
 *                  ramp 0x10000 (+0x38 <- +0xAC, +0x3C rate, +0xA8 time), clamped 0..0x7F0000;
 *                - pitch: note u16 +0x50 << 16 + s8 +0xC0 cents, pitch wheel (+0xB8, range
 *                  +0x6A down / +0x6B up), vibrato -> func_80019AD4 / func_8001A5D8 ->
 *                  + the two accumulators -> (x pitch-wheel scale func_800214A8) ->
 *                  func_80014A0C(v, pitch);
 *                - volume = +0x30 x group vol / fade (0x8004F300 + 0x28 * group u8 +0xBE)
 *                  x music/sfx master (group 0x16 / 0x15 by +0x4C) x curve u8 0x8004F2B8[+0x2F]
 *                  x channel volume func_80021428; pan / span / aux from the channel
 *                  (func_80021448 / 80021468 / 80021528, +0x99 / +0x9A); mono mode
 *                  u8 0x8004F2F8 forces pan 0x400000, span 0;  -> +0xC2 = vol >> 8;
 *                  func_80014A74(v, vol, pan, span, aux);
 *              then the 32 group faders 0x8004F300..0x8004F800 (0x28 each: two ramps, the first
 *              one fires a completion action +0x15: 1 func_80018D40, 2 func_80018C2C,
 *              3 func_800190AC(id, 0, 0)), then func_80014D14().
 *              Divisions keep the ROM's trap (break 7) as a fault: pp_div_u32 / pp_rem_u32.
 *              Callees whose port takes fewer arguments than the ROM call leaves in a1
 *              (func_80021428 etc. ignore a1) are called with the port's signature.
 */
#include "pp_rt.h"

#define TICK()  pp_ld_u32(0x8004BE90u)
#define CLAMP7F(x) ((s32)(x) < 0x7F0001 ? (s32)(x) : 0x7F0000)

static u32 lfo(u32 ph_addr, u32 period)
{
    u32 ph = pp_ld_u32(ph_addr) + TICK();
    pp_st_u32(ph_addr, ph);
    ph = pp_ld_u32(ph_addr);
    u32 a0 = pp_div_u32(pp_rem_u32(ph, period) << 4, period >> 8) & 0xFFFF;
    return (u32)pp_call_i(0x8001E7BCu, "i", "func_8001E7BC", 1, pp_ai(a0));
}

/* ramp: dst = target - (time >> 8) * rate, clamped 0..0x7F0000 (unsigned upper test) */
static void ramp(u32 s2, u32 dst, u32 target, u32 rate, u32 time)
{
    s32 v = (s32)(pp_ld_u32(s2 + target) - (pp_ld_u32(s2 + time) >> 8) * pp_ld_u32(s2 + rate));
    pp_st_u32(s2 + dst, (u32)v);
    if (v < 0) {
        pp_st_u32(s2 + dst, 0);
    } else {
        u32 c = pp_ld_u32(s2 + dst);
        pp_st_u32(s2 + dst, c < 0x7F0001u ? c : 0x7F0000u);
    }
}

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_8001A658(void)
{
    u32 s2 = 0x8004BEB8u;
    s32 s6 = 0;
    if (pp_ld_u8(0x8004FA18u) == 0)
        goto groups;
    do {
        u32 s0, a3, a1;
        s32 s1, vol;
        if (pp_ld_u32(s2) != 0) {
            pp_call_v(0x80023E9Cu, "i", "func_80023E9C", 1, pp_ai(s2));
        } else if (pp_call_i(0x8001467Cu, "i", "func_8001467C", 1, pp_ai((u32)s6)) == 0) {
            goto next;
        }
        if (pp_ld_u8(s2 + 0xBD) != 0)
            goto next;
        /* two LFOs */
        for (s32 k = 0; k < 0x18; k += 0xC) {
            u32 q = s2 + (u32)k;
            u32 per = pp_ld_u32(q + 0x16C);
            if (per != 0) {
                u32 v = lfo(q + 0x168, per);
                pp_st_u8(q + 0x170, (u8)(v >> 8));
                pp_st_u8(q + 0x171, (u8)v);
            }
        }
        /* vibrato LFO */
        if (pp_ld_u32(s2 + 0x24) & 0x4000u) {
            u32 per = pp_ld_u32(s2 + 0x70);
            u32 ph = pp_ld_u32(s2 + 0x6C) + TICK();
            pp_st_u32(s2 + 0x6C, ph);
            ph = pp_ld_u32(s2 + 0x6C);
            u32 a0 = pp_div_u32(pp_rem_u32(ph, per) << 4, per >> 8) & 0xFFFF;
            pp_st_u32(s2 + 0x74, (u32)pp_call_i(0x8001E7BCu, "i", "func_8001E7BC", 1, pp_ai(a0)));
        }
        /* two step counters */
        for (u32 a0 = 0; a0 != 2; a0++) {
            if (pp_ld_u8(s2 + 0x48 + a0) == 0)
                continue;
            u8 c = (u8)(pp_ld_u8(s2 + 0xB0 + a0) - 1);
            pp_st_u8(s2 + 0xB0 + a0, c);
            if (c == 0) {
                pp_st_u8(s2 + 0xB0 + a0, pp_ld_u8(s2 + 0x48 + a0));
                pp_st_u32(s2 + 0x40 + 4 * a0, 0);
            } else {
                pp_st_u32(s2 + 0x40 + 4 * a0, pp_ld_u32(s2 + 0x40 + 4 * a0) + pp_ld_u32(s2 + 0x7C + 4 * a0));
            }
        }
        /* sustain pedal -> 0x40000000 */
        if (pp_ld_u8(s2 + 0x4A) != 0xFF &&
            !((s32)pp_call_i(0x800214E8u, "i", "func_800214E8", 1, pp_ai(s2)) < 0x1F81))
            pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) | 0x40000000u);
        else
            pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) & 0xBFFFFFFFu);
        s0 = pp_ld_u32(s2 + 0x24);
        if (!(s0 & 0x1000u)) {
            if (pp_ld_u8(s2 + 0x4A) != 0xFF) {
                if ((s32)pp_call_i(0x80021508u, "i", "func_80021508", 1, pp_ai(s2)) < 0x1F81) {
                    pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) & ~0x800u);
                    pp_call_v(0x80020FDCu, "iii", "func_80020FDC", 3,
                              pp_ai(pp_ld_u8(s2 + 0x4A)), pp_ai(pp_ld_u8(s2 + 0x4B)), pp_ai(0));
                    s0 = pp_ld_u32(s2 + 0x24);
                } else {
                    s0 = pp_ld_u32(s2 + 0x24);
                    if (!(s0 & 0x800u)) {
                        pp_call_v(0x80019BE4u, "i", "func_80019BE4", 1, pp_ai(s2));
                        s0 = pp_ld_u32(s2 + 0x24);
                    }
                    pp_st_u32(s2 + 0x24, s0 | 0x800u);
                    s0 = pp_ld_u32(s2 + 0x24);
                }
            }
            pp_st_u32(s2 + 0x24, s0 | 0x2000u);
            s0 = pp_ld_u32(s2 + 0x24);
        }
        if (s0 & 0x20u) {
            pp_st_u32(s2 + 0x24, s0 & ~0x20u);
            pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) | 0x10u);
            pp_call_v(0x800149BCu, "i", "func_800149BC", 1, pp_ai((u32)s6));
            s0 = pp_ld_u32(s2 + 0x24);
        }
        if ((s0 & 0x80u) && !(s0 & 0x40000000u)) {
            pp_st_u32(s2 + 0x24, s0 & ~0x90u);
            pp_call_v(0x800149DCu, "i", "func_800149DC", 1, pp_ai((u32)s6));
        }
        /* +0x28 timer */
        {
            u32 v0 = pp_ld_u32(s2 + 0x28);
            if (v0 != 0) {
                pp_st_u32(s2 + 0x28, v0 - (u32)pp_ld_u16(s2 + 0x2C) * TICK());
                if ((s32)pp_ld_u32(s2 + 0x28) < 0)
                    pp_st_u32(s2 + 0x28, 0);
            }
        }
        /* pan ramp */
        if (pp_ld_u32(s2 + 0x24) & 0x10000u) {
            ramp(s2, 0x38, 0xAC, 0x3C, 0xA8);
            pp_st_u32(s2 + 0xA8, pp_ld_u32(s2 + 0xA8) - TICK());
            if (pp_ld_u32(s2 + 0xA8) == 0) {
                pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) & 0xFFFEFFFFu);
                pp_st_u32(s2 + 0x38, pp_ld_u32(s2 + 0xAC));
            }
        }
        /* pitch */
        s1 = (s32)((u32)pp_ld_u16(s2 + 0x50) << 16) + ((s32)pp_ld_s8(s2 + 0xC0) << 16) / 100;
        s0 = pp_ld_u32(s2 + 0x24);
        {
            u32 pb;
            int have = 1;
            if (s0 & 0x40010u) {
                if (pp_ld_u8(s2 + 0x4A) == 0xFF) {
                    have = 0;
                } else {
                    pb = (u32)pp_call_i(0x80021488u, "i", "func_80021488", 1, pp_ai(s2));
                    pp_st_u8(s2 + 0xB8, (u8)(pb >> 8));
                    pp_st_u8(s2 + 0xB9, (u8)pb);
                    s0 = pp_ld_u32(s2 + 0x24);
                }
            } else {
                pb = pp_ld_u16(s2 + 0xB8);
            }
            if (have && pb != 0x2000u) {
                s32 d = (s32)(pb - 0x2000u);
                if (d >= 0)
                    s1 += (s32)(((u32)pp_ld_u8(s2 + 0x6B) * (u32)d) << 3);
                else
                    s1 += (s32)(((u32)pp_ld_u8(s2 + 0x6A) * (u32)d) << 3);
            }
        }
        if (s0 & 0x4000u) {
            u32 a1v = ((u32)pp_ld_u8(s2 + 0x78) << 8) + (u32)(((s32)pp_ld_u8(s2 + 0x79) << 8) / 100);
            u32 v1;
            if ((s0 & 0x8000u) && pp_ld_u8(s2 + 0x4A) != 0xFF) {
                u32 m = (u32)pp_call_i(0x800214C8u, "i", "func_800214C8", 1, pp_ai(s2));
                v1 = (u32)((s32)((u32)((s32)m >> 7) * pp_ld_u32(s2 + 0x74)) >> 7);
            } else {
                v1 = pp_ld_u32(s2 + 0x74);
            }
            s1 += (s32)(a1v * v1) >> 4;
        }
        {
            u32 p = (u32)pp_call_i(0x80019AD4u, "ii", "func_80019AD4", 2, pp_ai(s2), pp_ai((u32)s1));
            p = (u32)pp_call_i(0x8001A5D8u, "ii", "func_8001A5D8", 2, pp_ai(s2), pp_ai(p));
            p = p + pp_ld_u32(s2 + 0x40) + pp_ld_u32(s2 + 0x44);
            if (pp_ld_u8(s2 + 0x4A) != 0xFF)
                p = ((u32)pp_call_i(0x800214A8u, "i", "func_800214A8", 1, pp_ai(s2)) * (p >> 16)) >> 13;
            else
                p = p >> 16;
            pp_call_v(0x80014A0Cu, "ii", "func_80014A0C", 2, pp_ai((u32)s6), pp_ai(p & 0xFFFF));
        }
        a3 = 0;
        /* volume ramp */
        if (pp_ld_u32(s2 + 0x24) & 0x20000u) {
            ramp(s2, 0x30, 0x88, 0x84, 0xB4);
            pp_st_u32(s2 + 0xB4, pp_ld_u32(s2 + 0xB4) - TICK());
            if ((s32)pp_ld_u32(s2 + 0xB4) <= 0) {
                pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) & 0xFFFDFFFFu);
                pp_st_u32(s2 + 0x30, pp_ld_u32(s2 + 0x88));
            }
        }
        /* volume chain */
        {
            u32 g = 0x8004F300u + (u32)pp_ld_u8(s2 + 0xBE) * 0x28u;
            u32 m = 0x8004F300u + (pp_ld_u8(s2 + 0x4C) ? 0x16u : 0x15u) * 0x28u;
            u32 v1, a0;
            vol = (s32)((u32)((s32)pp_ld_u32(g + 0x18) >> 16) * (u32)((s32)pp_ld_u32(s2 + 0x30) >> 7));
            vol = (s32)((u32)((s32)pp_ld_u32(g) >> 16) * (u32)(vol >> 7));
            s1 = (s32)pp_ld_u32(s2 + 0x38);
            vol = (s32)((u32)((s32)pp_ld_u32(m) >> 16) * (u32)(vol >> 7));
            v1 = pp_ld_u8(s2 + 0x2F);
            if (v1 != 0xFF)
                vol = (s32)((u32)pp_ld_u8(0x8004F2B8u + v1) * (u32)(vol >> 7));
            a0 = pp_ld_u8(s2 + 0x4A);
            a1 = a0;
            if (pp_ld_u8(0x8004F2F8u) == 0) {
                if (a0 == 0xFF) {
                    a3 = 0;
                } else {
                    vol = (s32)((u32)((s32)(u32)pp_call_i(0x80021428u, "i", "func_80021428", 1, pp_ai(s2)) >> 7) * (u32)(vol >> 7));
                    if (s1 != 0x800000) {
                        s32 pn = (s32)(u32)pp_call_i(0x80021448u, "i", "func_80021448", 1, pp_ai(s2));
                        s1 = (s32)((u32)s1 + ((u32)((pn >> 7) - 0x40) << 16));
                        if (s1 < 0)
                            s1 = 0;
                        else
                            s1 = CLAMP7F(s1);
                    }
                    a3 = (u32)pp_call_i(0x80021468u, "i", "func_80021468", 1, pp_ai(s2)) << 9;
                    a3 = (u32)CLAMP7F(a3);
                }
            } else {
                if (a0 != 0xFF)
                    vol = (s32)((u32)((s32)(u32)pp_call_i(0x80021428u, "i", "func_80021428", 1, pp_ai(s2)) >> 7) * (u32)(vol >> 7));
                s1 = 0x400000;
            }
            v1 = 0;
            if (a1 != 0xFF) {
                s32 x = (s32)(u32)pp_call_i(0x80021528u, "i", "func_80021528", 1, pp_ai(s2));
                s32 y = (s32)((u32)(x >> 7) * (u32)vol) >> 7;
                y = CLAMP7F(y);
                y = (s32)((u32)(y >> 7) * (u32)pp_ld_u8(s2 + 0x99));
                y = CLAMP7F(y);
                y = (s32)(((u32)pp_ld_u8(s2 + 0x9A) << 16) + (u32)y);
                v1 = (u32)CLAMP7F(y);
            }
            {
                u32 t6 = (u32)(vol >> 8);
                pp_st_u8(s2 + 0xC2, (u8)(t6 >> 8));
                pp_st_u8(s2 + 0xC3, (u8)t6);
            }
            pp_call_v(0x80014A74u, "iiiii", "func_80014A74", 5, pp_ai((u32)s6), pp_ai((u32)vol),
                      pp_ai((u32)s1), pp_ai(a3), pp_ai(v1));
        }
    next:
        s6++;
        s2 += 0x1A0;
    } while (s6 < (s32)pp_ld_u8(0x8004FA18u));
groups:
    for (u32 s0 = 0x8004F300u; s0 != 0x8004F800u; s0 += 0x28) {
        u32 v1 = pp_ld_u32(s0 + 0xC);
        if (v1 != 0) {
            s32 v0 = (s32)(pp_ld_u32(s0 + 4) - pp_ld_u32(s0 + 8) * (u32)((s32)v1 >> 8));
            u32 tick;
            pp_st_u32(s0, (u32)v0);
            tick = TICK();
            if (v0 < 0) {
                pp_st_u32(s0, 0);
                v1 = pp_ld_u32(s0 + 0xC);
            }
            v1 = v1 - tick;
            pp_st_u32(s0 + 0xC, v1);
            if (!((s32)v1 > 0)) {
                u32 act = pp_ld_u8(s0 + 0x15);
                pp_st_u32(s0 + 0xC, 0);
                pp_st_u32(s0, pp_ld_u32(s0 + 4));
                if (act == 1)
                    pp_call_v(0x80018D40u, "i", "func_80018D40", 1, pp_ai(pp_ld_u32(s0 + 0x10)));
                else if (act == 2)
                    pp_call_v(0x80018C2Cu, "i", "func_80018C2C", 1, pp_ai(pp_ld_u32(s0 + 0x10)));
                else if (act == 3)
                    pp_call_v(0x800190ACu, "iii", "func_800190AC", 3, pp_ai(pp_ld_u32(s0 + 0x10)), pp_ai(0), pp_ai(0));
            }
        }
        v1 = pp_ld_u32(s0 + 0x24);
        if (v1 != 0) {
            s32 v0 = (s32)(pp_ld_u32(s0 + 0x1C) - pp_ld_u32(s0 + 0x20) * (u32)((s32)v1 >> 8));
            u32 tick;
            pp_st_u32(s0 + 0x18, (u32)v0);
            tick = TICK();
            if (v0 < 0) {
                pp_st_u32(s0 + 0x18, 0);
                v1 = pp_ld_u32(s0 + 0x24);
            }
            v1 = v1 - tick;
            pp_st_u32(s0 + 0x24, v1);
            if (!((s32)v1 > 0)) {
                pp_st_u32(s0 + 0x24, 0);
                pp_st_u32(s0 + 0x18, pp_ld_u32(s0 + 0x1C));
            }
        }
    }
    pp_call_v(0x80014D14u, "", "func_80014D14", 0);
}

PPRet pp_thunk_func_8001A658(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8001A658();
    return r;
}
const PPPortInfo pp_info_func_8001A658 = { "func_8001A658", 0x8001A658u, "", 'v', 32, pp_thunk_func_8001A658, 'o' };

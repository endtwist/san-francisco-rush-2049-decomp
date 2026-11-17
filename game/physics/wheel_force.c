/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : wheel_force
 *   ROM addr : 0x800C6AA0   size: 1564 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_entity_update/entity_update.c (byte-matched; lock src/blob/groups/frontier_entity_update/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/wheel_force.c (see docs/058). */
#include "pp_rt.h"

static void pp_eu_nop(void);
void pp_wheel_force(u32 car, u32 pos, u32 out, u32 surf, u32 mat, s32 wheel);

/* NOTE: wheel_force.list: ROM stack slot 180(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: wheel_force.pt: ROM stack slot 252(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: wheel_force.h: ROM stack slot 268(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: wheel_force.quad: ROM stack slot 278(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: wheel_force.idx: ROM stack slot 282(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: wheel_force.m: ROM stack slot 292(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

static /* eu_nop @ 0x00000000: mechanically ported by port.py */
void pp_eu_nop(void)
{
    {
    }
}

/* wheel_force @ 0x800C6AA0: mechanically ported by port.py */
void pp_wheel_force(u32 car, u32 pos, u32 out, u32 surf, u32 mat, s32 wheel)
{
    PP_FRAME(_fp, 328);
    u32 _fp_rom = _fp + 0;   /* the ROM's 328-byte frame (data/romslots.txt) */
    {
        u32 i;
        u32 p;
        u16 bestIdx;
        u8 n;
        u32 node;
        u32 off;
        f32 bestAbs;
        f32 bestH;
        u32 poly;
        u32 best;
        f32 x;
        f32 z;
        best = 0;
        bestAbs = 2.5e2f;
        if (pp_ld_f32(pos + 0 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(pos + 0 * 4u)) != pp_ld_f32(pos + 0 * 4u))
            {
                x = pp_ld_f32(pos + 0 * 4u) - 1.0f;
            }
        else
            {
                x = pp_ld_f32(pos + 0 * 4u);
            }
        if (pp_ld_f32(pos + 2 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(pos + 2 * 4u)) != pp_ld_f32(pos + 2 * 4u))
            {
                z = pp_ld_f32(pos + 2 * 4u) - 1.0f;
            }
        else
            {
                z = pp_ld_f32(pos + 2 * 4u);
            }
        node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(car + 928 /*EUCar.node*/ + (u32)wheel * 4u)), pp_ai((u32)(s16)pp_f2i_s32(x)), pp_ai((u32)(s16)pp_f2i_s32(z)), pp_ai(_fp_rom + 278));
        if (node == 0)
            {
                goto miss;
            }
        pp_st_u32(car + 928 /*EUCar.node*/ + (u32)wheel * 4u, node);
        off = pp_ld_u16(node + 12 /*QNode.child*/ + (u32)pp_ld_s16(_fp_rom + 278) * 2u);
        if (pp_ld_u8(node + 3 /*QNode.mask*/) & (16 << (pp_ld_s16(_fp_rom + 278) & 31)))
            {
                off = off | 65536;
            }
        if (off != 0)
            {
                p = pp_ld_u32(0x80152460u) + off * 1u;
                n = pp_ld_u8(p++);
                pp_call_v(0x800ADCE0u, "iiii", "trk_polylist_decode", 4, pp_ai(p), pp_ai((u32)(s32)n), pp_ai(_fp_rom + 180), pp_ai(pp_ld_u16(car + 1440 /*EUCar.hint*/ + (u32)wheel * 2u)));
                for (i = 0; i < n; i++)
                    {
                        poly = pp_ld_u32(0x801497F8u) + pp_ld_u16(_fp_rom + 180 + i * 2u) * 24u;
                        if ((pp_ld_u16(poly + 0 /*Poly.type*/) & 15) == 5 || (pp_ld_u16(poly + 0 /*Poly.type*/) & 15) == 6 || (pp_ld_u16(poly + 0 /*Poly.type*/) & 15) == 15)
                            {
                                continue;
                            }
                        pp_st_f32(_fp_rom + 268, bestAbs);
                        if ((s16)pp_call_i(0x800C3AD0u, "iiiiiiif", "trk_poly_test", 8, pp_ai(poly), pp_ai(pos), pp_ai(0), pp_ai(_fp_rom + 252), pp_ai(_fp_rom + 268), pp_ai(_fp_rom + 282), pp_ai(_fp_rom + 292), pp_af(-5.0f)) != 0)
                            {
                                if (-5.0f < pp_ld_f32(_fp_rom + 268) && pp_ld_f32(_fp_rom + 268) < bestAbs)
                                    {
                                        best = poly;
                                        bestIdx = pp_ld_u16(_fp_rom + 282);
                                        bestAbs = pp_ld_f32(_fp_rom + 268);
                                        pp_st_f32(out + 0 * 4u, pp_ld_f32(_fp_rom + 252 + 0 * 4u));
                                        pp_st_f32(out + 1 * 4u, pp_ld_f32(_fp_rom + 252 + 1 * 4u));
                                        pp_st_f32(out + 2 * 4u, pp_ld_f32(_fp_rom + 252 + 2 * 4u));
                                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(_fp_rom + 292), pp_ai(mat));
                                        pp_st_u16(car + 1440 /*EUCar.hint*/ + (u32)wheel * 2u, pp_ld_u16(_fp_rom + 180 + i * 2u));
                                    }
                            }
                    }
                if (bestAbs != 2.5e2f)
                    {
                        if (pp_ld_f32(out + 1 * 4u) < 1.0f && (pp_ld_u16(best + 2 /*Poly.cnt*/) & 48))
                            {
                                pp_st_u32(car + 1608 /*EUCar.p1608*/, best);
                            }
                        if (pp_ld_u16(best + 0 /*Poly.type*/) & 8192)
                            {
                                pp_call_v(0x800AD128u, "iiiiif", "trk_road_tube", 6, pp_ai((u32)(s32)best), pp_ai(bestIdx), pp_ai(pos), pp_ai(out), pp_ai(mat), pp_af(2.5e2f));
                                if (pp_ld_f32(out + 1 * 4u) < -5.0f)
                                    {
                                        goto miss;
                                    }
                            }
                        else
                            if (pp_ld_u16(best + 0 /*Poly.type*/) & 4096)
                                {
                                    pp_call_v(0x800ACC18u, "iiiii", "fPathInterp", 5, pp_ai((u32)(s32)best), pp_ai(bestIdx), pp_ai(pos), pp_ai(out), pp_ai(mat));
                                }
                        pp_st_s32(surf, pp_ld_u16(best + 0 /*Poly.type*/) & 15);
                        pp_st_s16(car + 1564 /*EUCar.kind*/ + (u32)wheel * 2u, (s16)((pp_ld_u16(best + 0 /*Poly.type*/) & 240) >> 4));
                        pp_st_s16(car + 1572 /*EUCar.slope*/ + (u32)wheel * 2u, (s16)((pp_ld_u16(best + 0 /*Poly.type*/) & 3840) >> 8));
                        if (pp_ld_u16(best + 0 /*Poly.type*/) & 32768)
                            {
                                pp_st_s16(car + 1572 /*EUCar.slope*/ + (u32)wheel * 2u, (s16)-pp_ld_s16(car + 1572 /*EUCar.slope*/ + (u32)wheel * 2u));
                            }
                        pp_st_u16(car + 1580 /*EUCar.attr*/ + (u32)wheel * 2u, pp_ld_u16(best + 2 /*Poly.cnt*/));
                        if (pp_ld_u16(best + 2 /*Poly.cnt*/) & 48)
                            {
                                pp_st_u16(car + 1580 /*EUCar.attr*/ + (u32)wheel * 2u, (u16)(pp_ld_u16(car + 1580 /*EUCar.attr*/ + (u32)wheel * 2u) & 2047));
                            }
                        if ((pp_ld_s32(surf) == 3 || pp_ld_s32(surf) == 4 || pp_ld_s32(surf) == 7) && pp_ld_f32(out + 1 * 4u) < 0.25f)
                            {
                                if (pp_ld_s8(0x80152818u + (u32)pp_ld_s16(car + 1990 /*EUCar.id*/) * 952u + 857 /*EUSlot.b857*/) == 0 && pp_ld_s8(0x80152818u + (u32)pp_ld_s16(car + 1990 /*EUCar.id*/) * 952u + 856 /*EUSlot.b856*/) == 0 && pp_ld_s16(car + 1732 /*EUCar.s1732*/) == -1)
                                    {
                                        if (pp_ld_s8(0x80152818u + (u32)pp_ld_s16(car + 1990 /*EUCar.id*/) * 952u + 859 /*EUSlot.place*/))
                                            {
                                            }
                                        if (pp_ld_s32(surf) == 4)
                                            {
                                                pp_call_v(0x800C55E4u, "iii", "battle_kill_credit", 3, pp_ai((u32)(s8)pp_ld_s16(car + 1990 /*EUCar.id*/)), pp_ai((u32)(s8)pp_ld_s16(car + 1990 /*EUCar.id*/)), pp_ai((u32)(s8)-1));
                                                pp_st_u8(car + 1600 /*EUCar.b1600*/, 1);
                                            }
                                        else
                                            if (pp_ld_s32(surf) == 7)
                                                {
                                                    pp_st_u8(car + 1741 /*EUCar.b1741*/, 1);
                                                    pp_call_v(0x800C54F0u, "ii", "car_respawn_start", 2, pp_ai((u32)pp_ld_s16(car + 1990 /*EUCar.id*/)), pp_ai(1));
                                                }
                                            else
                                                {
                                                    pp_st_u8(car + 1741 /*EUCar.b1741*/, 1);
                                                    pp_call_v(0x800C54F0u, "ii", "car_respawn_start", 2, pp_ai((u32)pp_ld_s16(car + 1990 /*EUCar.id*/)), pp_ai(1));
                                                    (s32)pp_call_i(0x800B61A8u, "iiii", "sfx_play", 4, pp_ai(21), pp_ai(0), pp_ai(1), pp_ai(2));
                                                    pp_eu_nop();
                                                }
                                    }
                            }
                        return;
                    }
            }
miss:
        pp_st_s32(surf, 0);
        pp_st_s16(car + 1564 /*EUCar.kind*/ + (u32)wheel * 2u, 0);
        pp_st_s16(car + 1572 /*EUCar.slope*/ + (u32)wheel * 2u, 0);
        pp_st_u16(car + 1580 /*EUCar.attr*/ + (u32)wheel * 2u, 0);
        pp_st_f32(out + 0 * 4u, pp_ld_f32(pos + 0 * 4u));
        pp_st_f32(out + 1 * 4u, pp_ld_f32(pos + 1 * 4u) - -2.0e2f);
        pp_st_f32(out + 2 * 4u, pp_ld_f32(pos + 2 * 4u));
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(0x8011418Cu), pp_ai(mat));
    }
}

PPRet pp_thunk_wheel_force(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_wheel_force(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_wheel_force = { "wheel_force", 0x800C6AA0u, "iiiiii", 'v', 32, pp_thunk_wheel_force, 'g' };

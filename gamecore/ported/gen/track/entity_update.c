/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_update
 *   ROM addr : 0x800C6AA0   size: 1564 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_entity_update/entity_update.c (byte-matched; lock src/blob/groups/frontier_entity_update/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/entity_update.c (see docs/058). */
#include "pp_rt.h"

static void pp_eu_nop(void);
void pp_entity_update(u32 car, u32 pos, u32 out, u32 surf, u32 mat, s32 wheel);

/* NOTE: entity_update.list: ROM stack slot 180(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: entity_update.pt: ROM stack slot 252(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: entity_update.h: ROM stack slot 268(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: entity_update.quad: ROM stack slot 278(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: entity_update.idx: ROM stack slot 282(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: entity_update.m: ROM stack slot 292(sp) of the 328-byte frame (data/romslots.txt, verified in retail code) */

static /* eu_nop @ 0x00000000: mechanically ported by port.py */
void pp_eu_nop(void)
{
    {
    }
}

/* entity_update @ 0x800C6AA0: mechanically ported by port.py */
void pp_entity_update(u32 car, u32 pos, u32 out, u32 surf, u32 mat, s32 wheel)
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
        (best = (u32)(((u32)((((u32)(0)))))));
        (bestAbs = (f32)(0x1.f400000000000p+7f));
        if (((pp_ld_f32((pos + (u32)(0) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32((pos + (u32)(0) * 4u))))) != pp_ld_f32((pos + (u32)(0) * 4u)))))
            {
                (x = (f32)((pp_ld_f32((pos + (u32)(0) * 4u)) - 0x1.0000000000000p+0f)));
            }
        else
            {
                (x = (f32)(pp_ld_f32((pos + (u32)(0) * 4u))));
            }
        if (((pp_ld_f32((pos + (u32)(2) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32((pos + (u32)(2) * 4u))))) != pp_ld_f32((pos + (u32)(2) * 4u)))))
            {
                (z = (f32)((pp_ld_f32((pos + (u32)(2) * 4u)) - 0x1.0000000000000p+0f)));
            }
        else
            {
                (z = (f32)(pp_ld_f32((pos + (u32)(2) * 4u))));
            }
        (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(((car + 928 /*EUCar.node*/) + (u32)(wheel) * 4u)))), pp_ai((u32)(((s16)(pp_f2i_s32(x))))), pp_ai((u32)(((s16)(pp_f2i_s32(z))))), pp_ai((u32)((_fp_rom + 278))))))));
        if ((node == ((u32)((((u32)(0)))))))
            {
                goto miss;
            }
        pp_st_u32(((car + 928 /*EUCar.node*/) + (u32)(wheel) * 4u), node);
        (off = (u32)(((u32)(pp_ld_u16(((node + 12 /*QNode.child*/) + (u32)(pp_ld_s16((_fp_rom + 278))) * 2u))))));
        if ((((s32)(pp_ld_u8((node + 3 /*QNode.mask*/)))) & ((16 << ((((s32)(pp_ld_s16((_fp_rom + 278))))) & 31)))))
            {
                (off = (u32)((u32)off | (u32)(((u32)(65536)))));
            }
        if ((off != ((u32)(0))))
            {
                (p = (u32)(((u32)(pp_ld_u32(0x80152460u)) + (u32)(off) * 1u)));
                (n = (u8)(pp_ld_u8((p++))));
                pp_call_v(0x800ADCE0u, "iiii", "func_800ADCE0", 4, pp_ai((u32)(p)), pp_ai((u32)(((s32)(n)))), pp_ai((u32)((_fp_rom + 180))), pp_ai((u32)(((u32)(pp_ld_u16(((car + 1440 /*EUCar.hint*/) + (u32)(wheel) * 2u)))))));
                for ((i = (u32)(((u32)(0)))); (i < ((u32)(n))); (i++))
                    {
                        (poly = (u32)((pp_ld_u32(0x801497F8u) + (u32)(pp_ld_u16(((_fp_rom + 180) + (u32)(i) * 2u))) * 24u)));
                        if ((((((((s32)(pp_ld_u16((poly + 0 /*Poly.type*/)))) & 15)) == 5) || (((((s32)(pp_ld_u16((poly + 0 /*Poly.type*/)))) & 15)) == 6)) || (((((s32)(pp_ld_u16((poly + 0 /*Poly.type*/)))) & 15)) == 15)))
                            {
                                continue;
                            }
                        pp_st_f32((_fp_rom + 268), bestAbs);
                        if ((((s32)(((s16)pp_call_i(0x800C3AD0u, "iiiiiiif", "func_800C3AD0", 8, pp_ai((u32)(poly)), pp_ai((u32)(pos)), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)((_fp_rom + 252))), pp_ai((u32)((_fp_rom + 268))), pp_ai((u32)(((u32)((_fp_rom + 282))))), pp_ai((u32)(((u32)((_fp_rom + 292))))), pp_af((-0x1.4000000000000p+2f)))))) != 0))
                            {
                                if ((((-0x1.4000000000000p+2f) < pp_ld_f32((_fp_rom + 268))) && (pp_ld_f32((_fp_rom + 268)) < bestAbs)))
                                    {
                                        (best = (u32)(poly));
                                        (bestIdx = (u16)(pp_ld_u16((_fp_rom + 282))));
                                        (bestAbs = (f32)(pp_ld_f32((_fp_rom + 268))));
                                        pp_st_f32((out + (u32)(0) * 4u), pp_ld_f32(((_fp_rom + 252) + (u32)(0) * 4u)));
                                        pp_st_f32((out + (u32)(1) * 4u), pp_ld_f32(((_fp_rom + 252) + (u32)(1) * 4u)));
                                        pp_st_f32((out + (u32)(2) * 4u), pp_ld_f32(((_fp_rom + 252) + (u32)(2) * 4u)));
                                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)((_fp_rom + 292))))), pp_ai((u32)(((u32)(mat)))));
                                        pp_st_u16(((car + 1440 /*EUCar.hint*/) + (u32)(wheel) * 2u), pp_ld_u16(((_fp_rom + 180) + (u32)(i) * 2u)));
                                    }
                            }
                    }
                if ((bestAbs != 0x1.f400000000000p+7f))
                    {
                        if (((pp_ld_f32((out + (u32)(1) * 4u)) < 0x1.0000000000000p+0f) && ((((s32)(pp_ld_u16((best + 2 /*Poly.cnt*/)))) & 48))))
                            {
                                pp_st_u32((car + 1608 /*EUCar.p1608*/), best);
                            }
                        if ((((s32)(pp_ld_u16((best + 0 /*Poly.type*/)))) & 8192))
                            {
                                pp_call_v(0x800AD128u, "iiiiif", "steering_sensitivity", 6, pp_ai((u32)(((s32)(best)))), pp_ai((u32)(bestIdx)), pp_ai((u32)(pos)), pp_ai((u32)(out)), pp_ai((u32)(mat)), pp_af(0x1.f400000000000p+7f));
                                if ((pp_ld_f32((out + (u32)(1) * 4u)) < (-0x1.4000000000000p+2f)))
                                    {
                                        goto miss;
                                    }
                            }
                        else
                            if ((((s32)(pp_ld_u16((best + 0 /*Poly.type*/)))) & 4096))
                                {
                                    pp_call_v(0x800ACC18u, "iiiii", "traction_control", 5, pp_ai((u32)(((s32)(best)))), pp_ai((u32)(bestIdx)), pp_ai((u32)(pos)), pp_ai((u32)(out)), pp_ai((u32)(mat)));
                                }
                        pp_st_s32(surf, (((s32)(pp_ld_u16((best + 0 /*Poly.type*/)))) & 15));
                        pp_st_s16(((car + 1564 /*EUCar.kind*/) + (u32)(wheel) * 2u), ((s16)((((((s32)(pp_ld_u16((best + 0 /*Poly.type*/)))) & 240)) >> 4))));
                        pp_st_s16(((car + 1572 /*EUCar.slope*/) + (u32)(wheel) * 2u), ((s16)((((((s32)(pp_ld_u16((best + 0 /*Poly.type*/)))) & 3840)) >> 8))));
                        if ((((s32)(pp_ld_u16((best + 0 /*Poly.type*/)))) & 32768))
                            {
                                pp_st_s16(((car + 1572 /*EUCar.slope*/) + (u32)(wheel) * 2u), ((s16)((-((s32)(pp_ld_s16(((car + 1572 /*EUCar.slope*/) + (u32)(wheel) * 2u))))))));
                            }
                        pp_st_u16(((car + 1580 /*EUCar.attr*/) + (u32)(wheel) * 2u), pp_ld_u16((best + 2 /*Poly.cnt*/)));
                        if ((((s32)(pp_ld_u16((best + 2 /*Poly.cnt*/)))) & 48))
                            {
                                ({ u32 _t1 = ((car + 1580 /*EUCar.attr*/) + (u32)(wheel) * 2u); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) & (s32)(2047))); });
                            }
                        if ((((((pp_ld_s32(surf) == 3) || (pp_ld_s32(surf) == 4)) || (pp_ld_s32(surf) == 7))) && (pp_ld_f32((out + (u32)(1) * 4u)) < 0x1.0000000000000p-2f)))
                            {
                                if ((((((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16((car + 1990 /*EUCar.id*/))) * 952u) + 857 /*EUSlot.b857*/)))) == 0) && (((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16((car + 1990 /*EUCar.id*/))) * 952u) + 856 /*EUSlot.b856*/)))) == 0)) && (((s32)(pp_ld_s16((car + 1732 /*EUCar.s1732*/)))) == (-1))))
                                    {
                                        if (pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16((car + 1990 /*EUCar.id*/))) * 952u) + 859 /*EUSlot.place*/)))
                                            {
                                            }
                                        if ((pp_ld_s32(surf) == 4))
                                            {
                                                pp_call_v(0x800C55E4u, "iii", "effect_cleanup", 3, pp_ai((u32)(((s8)(pp_ld_s16((car + 1990 /*EUCar.id*/)))))), pp_ai((u32)(((s8)(pp_ld_s16((car + 1990 /*EUCar.id*/)))))), pp_ai((u32)(((s8)((-1))))));
                                                pp_st_u8((car + 1600 /*EUCar.b1600*/), ((u8)(1)));
                                            }
                                        else
                                            if ((pp_ld_s32(surf) == 7))
                                                {
                                                    pp_st_u8((car + 1741 /*EUCar.b1741*/), ((u8)(1)));
                                                    pp_call_v(0x800C54F0u, "ii", "func_800C54F0", 2, pp_ai((u32)(pp_ld_s16((car + 1990 /*EUCar.id*/)))), pp_ai((u32)(1)));
                                                }
                                            else
                                                {
                                                    pp_st_u8((car + 1741 /*EUCar.b1741*/), ((u8)(1)));
                                                    pp_call_v(0x800C54F0u, "ii", "func_800C54F0", 2, pp_ai((u32)(pp_ld_s16((car + 1990 /*EUCar.id*/)))), pp_ai((u32)(1)));
                                                    ((s32)pp_call_i(0x800B61A8u, "iiii", "func_800B61A8", 4, pp_ai((u32)(21)), pp_ai((u32)(0)), pp_ai((u32)(1)), pp_ai((u32)(((u8)(2))))));
                                                    pp_eu_nop();
                                                }
                                    }
                            }
                        return;
                    }
            }
miss:
        pp_st_s32(surf, 0);
        pp_st_s16(((car + 1564 /*EUCar.kind*/) + (u32)(wheel) * 2u), ((s16)(0)));
        pp_st_s16(((car + 1572 /*EUCar.slope*/) + (u32)(wheel) * 2u), ((s16)(0)));
        pp_st_u16(((car + 1580 /*EUCar.attr*/) + (u32)(wheel) * 2u), ((u16)(0)));
        pp_st_f32((out + (u32)(0) * 4u), pp_ld_f32((pos + (u32)(0) * 4u)));
        pp_st_f32((out + (u32)(1) * 4u), (pp_ld_f32((pos + (u32)(1) * 4u)) - (-0x1.9000000000000p+7f)));
        pp_st_f32((out + (u32)(2) * 4u), pp_ld_f32((pos + (u32)(2) * 4u)));
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)(mat)))));
    }
}

PPRet pp_thunk_entity_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_update((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_entity_update = { "entity_update", 0x800C6AA0u, "iiiiii", 'v', 32, pp_thunk_entity_update, 'g' };

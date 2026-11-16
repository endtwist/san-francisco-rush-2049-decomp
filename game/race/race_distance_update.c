/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_distance_update
 *   ROM addr : 0x800ECC18   size: 2644 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/world_gravity_apply.c (byte-matched; lock src/blob/world_gravity_apply.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/race_distance_update.c (see docs/058). */
#include "pp_rt.h"

void pp_race_distance_update(void);

/* race_distance_update @ 0x800ECC18: mechanically ported by port.py */
void pp_race_distance_update(void)
{
    PP_FRAME(_fp, 48);
    {
        s16 i;
        s32 slot;
        s32 j;
        s16 end;
        s32 k;
        u32 m;
        u32 m2;
        u32 gc;
        s32 limit;
        f32 best;
        s16 last;
        f32 dist;
        f32 dx;
        f32 dy;
        f32 dz;
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s8(0x80152744u)))); (i++))
            {
                (slot = (s32)(((s32)(pp_ld_s16(((0x8014A250u + (u32)(i) * 2056u) + 1990 /*Model.slot*/))))));
                (m = (u32)((0x8014A250u + (u32)(slot) * 2056u)));
                (m2 = (u32)((0x8014A250u + (u32)(slot) * 2056u)));
                if (((s32)pp_call_i(0x800CF604u, "i", "func_800CF604", 1, pp_ai((u32)(((s16)(slot)))))))
                    {
                        (gc = (u32)((0x80152818u + (u32)(slot) * 952u)));
                        if ((((s32)(pp_ld_s8((gc + 239 /*Car.unkEF*/)))) == 1))
                            {
                                continue;
                            }
                        pp_st_s16(((_fp + 16) + (u32)(0) * 2u), pp_f2i_s16(pp_ld_f32(((m + 556 /*Model.pos*/) + (u32)(0) * 4u))));
                        pp_st_s16(((_fp + 16) + (u32)(1) * 2u), pp_f2i_s16(pp_ld_f32(((m + 556 /*Model.pos*/) + (u32)(1) * 4u))));
                        pp_st_s16(((_fp + 16) + (u32)(2) * 2u), pp_f2i_s16(pp_ld_f32(((m + 556 /*Model.pos*/) + (u32)(2) * 4u))));
                        (best = (f32)(0x1.5af1d80000000p+66f));
                        pp_st_s32((_fp + 8), 0);
                        pp_st_s32((_fp + 4), (-1));
                        (end = (s16)(((s16)(5))));
                        pp_st_s32((_fp + 0), ((s32)(pp_ld_s16((gc + 254 /*Car.unkFE*/)))));
                        for ((j = (s32)(0)); (j < ((s32)(end))); (j++))
                            {
                                (dx = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(0) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(0) * 2u)))))))));
                                (dy = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(1) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(1) * 2u)))))))));
                                (dz = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(2) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(2) * 2u)))))))));
                                (dist = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                                if ((dist < best))
                                    {
                                        (best = (f32)(dist));
                                        pp_st_s32((_fp + 8), pp_ld_s32((_fp + 0)));
                                    }
                                pp_call_v(0x800B9F60u, "iiii", "func_800B9F60", 4, pp_ai((u32)((-1))), pp_ai((u32)(pp_ld_s32((_fp + 0)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)((_fp + 0))));
                            }
                        if ((best > 0x1.3880000000000p+13f))
                            {
                                if ((((s32)(pp_ld_s16((gc + 250 /*Car.unkFA*/)))) >= 0))
                                    {
                                        if (((((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(pp_ld_s16((gc + 250 /*Car.unkFA*/))) * 16u) + 10 /*PathSet.count*/)))) - ((s32)(pp_ld_s16((gc + 252 /*Car.unkFC*/))))) >= 6))
                                            {
                                                (end = (s16)(((s16)((((s32)(pp_ld_s16((gc + 252 /*Car.unkFC*/)))) + 5)))));
                                            }
                                        else
                                            {
                                                (end = (s16)(((s16)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(pp_ld_s16((gc + 250 /*Car.unkFA*/))) * 16u) + 10 /*PathSet.count*/))))));
                                            }
                                        for ((j = (s32)(((s32)(pp_ld_s16((gc + 252 /*Car.unkFC*/)))))); (j < ((s32)(end))); (j++))
                                            {
                                                (dx = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(pp_ld_s16((gc + 250 /*Car.unkFA*/))) * 16u) + 12 /*PathSet.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(0) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(0) * 2u)))))))));
                                                (dy = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(pp_ld_s16((gc + 250 /*Car.unkFA*/))) * 16u) + 12 /*PathSet.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(1) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(1) * 2u)))))))));
                                                (dz = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(pp_ld_s16((gc + 250 /*Car.unkFA*/))) * 16u) + 12 /*PathSet.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(2) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(2) * 2u)))))))));
                                                (dist = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                                                if ((dist < best))
                                                    {
                                                        pp_st_s32((_fp + 8), j);
                                                        pp_st_s32((_fp + 4), ((s32)(pp_ld_s16((gc + 250 /*Car.unkFA*/)))));
                                                        (best = (f32)(dist));
                                                    }
                                            }
                                    }
                                else
                                    if ((((s32)(pp_ld_s16((gc + 254 /*Car.unkFE*/)))) != ((s32)(pp_ld_s16((gc + 252 /*Car.unkFC*/))))))
                                        {
                                            (end = (s16)(((s16)(5))));
                                            pp_st_s32((_fp + 0), ((s32)(pp_ld_s16((gc + 252 /*Car.unkFC*/)))));
                                            for ((j = (s32)(0)); (j < ((s32)(end))); (j++))
                                                {
                                                    (dx = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(0) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(0) * 2u)))))))));
                                                    (dy = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(1) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(1) * 2u)))))))));
                                                    (dz = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(2) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(2) * 2u)))))))));
                                                    (dist = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                                                    if ((dist < best))
                                                        {
                                                            (best = (f32)(dist));
                                                            pp_st_s32((_fp + 8), pp_ld_s32((_fp + 0)));
                                                            pp_st_s32((_fp + 4), (-1));
                                                        }
                                                    pp_call_v(0x800B9F60u, "iiii", "func_800B9F60", 4, pp_ai((u32)((-1))), pp_ai((u32)(pp_ld_s32((_fp + 0)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)((_fp + 0))));
                                                }
                                        }
                            }
                        if ((best > 0x1.3880000000000p+15f))
                            {
                                if ((((s32)(pp_ld_s16((m + 2020 /*Model.unk7E4*/)))) < ((s32)(pp_ld_s16((m + 2018 /*Model.unk7E2*/))))))
                                    {
                                        (end = (s16)(((s16)(pp_ld_u16((0x801407F0u + 0 /*PathGraph.count*/))))));
                                    }
                                else
                                    {
                                        (end = (s16)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16((m + 2020 /*Model.unk7E4*/))) * 80u) + 46 /*Track.unk2E*/))));
                                    }
                                for ((j = (s32)(((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16((m + 2018 /*Model.unk7E2*/))) * 80u) + 46 /*Track.unk2E*/)))))); (j < ((s32)(end))); (j++))
                                    {
                                        (dx = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(0) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(0) * 2u)))))))));
                                        (dy = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(1) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(1) * 2u)))))))));
                                        (dz = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(2) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(2) * 2u)))))))));
                                        (dist = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                                        if ((dist < best))
                                            {
                                                (best = (f32)(dist));
                                                pp_st_s32((_fp + 8), j);
                                                pp_st_s32((_fp + 4), (-1));
                                                if ((dist <= 0x1.3880000000000p+13f))
                                                    {
                                                        break;
                                                    }
                                            }
                                    }
                                if ((j == ((s32)(end))))
                                    {
                                        for ((k = (s32)(0)); (k < ((s32)(pp_ld_u8((0x801407F0u + 8 /*PathGraph.numSets*/))))); (k++))
                                            {
                                                if ((((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(k) * 16u) + 0 /*PathSet.type*/)))) == 2))
                                                    {
                                                        continue;
                                                    }
                                                for ((j = (s32)(0)); (j < ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(k) * 16u) + 10 /*PathSet.count*/))))); (j++))
                                                    {
                                                        (dx = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(k) * 16u) + 12 /*PathSet.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(0) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(0) * 2u)))))))));
                                                        (dy = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(k) * 16u) + 12 /*PathSet.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(1) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(1) * 2u)))))))));
                                                        (dz = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(k) * 16u) + 12 /*PathSet.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(2) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(2) * 2u)))))))));
                                                        (dist = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                                                        if ((dist < best))
                                                            {
                                                                (best = (f32)(dist));
                                                                pp_st_s32((_fp + 8), j);
                                                                pp_st_s32((_fp + 4), k);
                                                                if ((dist <= 0x1.3880000000000p+11f))
                                                                    {
                                                                        break;
                                                                    }
                                                            }
                                                    }
                                                if ((j < ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(k) * 16u) + 10 /*PathSet.count*/))))))
                                                    {
                                                        break;
                                                    }
                                            }
                                        if ((k == ((s32)(pp_ld_u8((0x801407F0u + 8 /*PathGraph.numSets*/))))))
                                            {
                                                for ((j = (s32)(((s32)(pp_ld_s16((gc + 254 /*Car.unkFE*/)))))); ; )
                                                    {
                                                        (dx = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(0) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(0) * 2u)))))))));
                                                        (dy = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(1) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(1) * 2u)))))))));
                                                        (dz = (f32)(((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(j) * 6u) + 0 /*PathPoint.pos*/) + (u32)(2) * 2u)))) - ((s32)(pp_ld_s16(((_fp + 16) + (u32)(2) * 2u)))))))));
                                                        (dist = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                                                        if ((dist < best))
                                                            {
                                                                (best = (f32)(dist));
                                                                pp_st_s32((_fp + 8), j);
                                                                pp_st_s32((_fp + 4), (-1));
                                                                if ((dist <= 0x1.3880000000000p+13f))
                                                                    {
                                                                        break;
                                                                    }
                                                            }
                                                        (j++);
                                                        if ((j >= ((s32)(pp_ld_u16((0x801407F0u + 0 /*PathGraph.count*/))))))
                                                            {
                                                                (j = (s32)(0));
                                                            }
                                                        if ((j == ((s32)(pp_ld_s16((gc + 254 /*Car.unkFE*/))))))
                                                            {
                                                                break;
                                                            }
                                                    }
                                            }
                                    }
                            }
                        pp_st_s16((gc + 250 /*Car.unkFA*/), ((s16)(pp_ld_s32((_fp + 4)))));
                        pp_st_s16((gc + 252 /*Car.unkFC*/), ((s16)(pp_ld_s32((_fp + 8)))));
                        if ((best > 0x1.3880000000000p+15f))
                            {
                                continue;
                            }
                        if ((pp_ld_s32((_fp + 4)) >= 0))
                            {
                                ((s32)pp_call_i(0x800D3430u, "iiiii", "func_800D3430", 5, pp_ai((u32)(pp_ld_s32((_fp + 4)))), pp_ai((u32)(pp_ld_s32((_fp + 8)))), pp_ai((u32)((_fp + 4))), pp_ai((u32)((_fp + 8))), pp_ai((u32)(0))));
                            }
                        if ((pp_ld_s32((_fp + 8)) < ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16((m + 2018 /*Model.unk7E2*/))) * 80u) + 46 /*Track.unk2E*/))))))
                            {
                                continue;
                            }
                        if ((((s32)(pp_ld_s16((m + 2020 /*Model.unk7E4*/)))) < ((s32)(pp_ld_s16((m + 2018 /*Model.unk7E2*/))))))
                            {
                                (limit = (s32)(((s32)(pp_ld_u16((0x801407F0u + 0 /*PathGraph.count*/))))));
                            }
                        else
                            {
                                (limit = (s32)(((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16((m + 2020 /*Model.unk7E4*/))) * 80u) + 46 /*Track.unk2E*/))))));
                            }
                        if ((pp_ld_s32((_fp + 8)) >= limit))
                            {
                                continue;
                            }
                        pp_st_s16((gc + 254 /*Car.unkFE*/), ((s16)(pp_ld_s32((_fp + 8)))));
                        if ((((s32)(pp_ld_s16((gc + 250 /*Car.unkFA*/)))) >= 0))
                            {
                                (best = (f32)(0x0.0p+0f));
                            }
                        else
                            {
                                pp_call_v(0x800B9F60u, "iiii", "func_800B9F60", 4, pp_ai((u32)((-1))), pp_ai((u32)(pp_ld_s32((_fp + 8)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)((_fp + 12))));
                                pp_st_f32(((_fp + 24) + (u32)(0) * 4u), ((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 12))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(0) * 2u)))) - ((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 8))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(0) * 2u))))))));
                                pp_st_f32(((_fp + 24) + (u32)(1) * 4u), ((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 12))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(1) * 2u)))) - ((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 8))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(1) * 2u))))))));
                                pp_st_f32(((_fp + 24) + (u32)(2) * 4u), ((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 12))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(2) * 2u)))) - ((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 8))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(2) * 2u))))))));
                                pp_st_f32(((_fp + 24) + (u32)(1) * 4u), 0x0.0p+0f);
                                pp_call_f(0x80098A54u, "i", "func_80098A54", 1, pp_ai((u32)((_fp + 24))));
                                pp_st_f32(((_fp + 36) + (u32)(0) * 4u), (pp_ld_f32(((m + 556 /*Model.pos*/) + (u32)(0) * 4u)) - ((f32)(((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 8))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(0) * 2u))))))));
                                pp_st_f32(((_fp + 36) + (u32)(1) * 4u), (pp_ld_f32(((m + 556 /*Model.pos*/) + (u32)(1) * 4u)) - ((f32)(((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 8))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(1) * 2u))))))));
                                pp_st_f32(((_fp + 36) + (u32)(2) * 4u), (pp_ld_f32(((m + 556 /*Model.pos*/) + (u32)(2) * 4u)) - ((f32)(((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(pp_ld_s32((_fp + 8))) * 6u) + 0 /*PathPoint.pos*/) + (u32)(2) * 2u))))))));
                                (best = (f32)(((pp_ld_f32(((_fp + 36) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 24) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 36) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 24) + (u32)(2) * 4u))))));
                            }
                        pp_st_f32((gc + 256 /*Car.unk100*/), 0x0.0p+0f);
                        if ((((s32)(pp_ld_s8((m + 2024 /*Model.unk7E8*/)))) > 0))
                            {
                                ({ u32 _t1 = (gc + 256 /*Car.unk100*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)((pp_ld_f32(0x80152800u) + (((f32)(((((s32)(pp_ld_s8((m + 2024 /*Model.unk7E8*/)))) - 1)))) * pp_ld_f32(0x801543ACu)))))); });
                                (last = (s16)(((s16)((((((s32)(pp_ld_s16((m + 2018 /*Model.unk7E2*/)))) < ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 4 /*Track.unk4*/)))))) ? ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 8 /*Track.unk8*/)))) : ((s32)(pp_ld_s16((m + 2018 /*Model.unk7E2*/)))))))));
                                for (pp_st_s32((_fp + 0), ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 4 /*Track.unk4*/))))); (pp_ld_s32((_fp + 0)) < ((s32)(last))); ({ u32 _t2 = (_fp + 0); s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _o; }))
                                    {
                                        ({ u32 _t3 = (gc + 256 /*Car.unk100*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(pp_ld_f32(((((u32)((0x80151CE8u + (u32)(pp_ld_s32((_fp + 0))) * 80u)))) + 88 /*TrackLen.unk58*/))))); });
                                    }
                                if ((((s32)(last)) != ((s32)(pp_ld_s16((m + 2018 /*Model.unk7E2*/))))))
                                    {
                                        for (pp_st_s32((_fp + 0), ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*Track.unk2*/))))); (pp_ld_s32((_fp + 0)) < ((s32)(pp_ld_s16((m2 + 2018 /*Model.unk7E2*/))))); ({ u32 _t4 = (_fp + 0); s32 _o = pp_ld_s32(_t4); s32 _n = (s32)(_o + 1); pp_st_s32(_t4, _n); _o; }))
                                            {
                                                ({ u32 _t5 = (gc + 256 /*Car.unk100*/); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) + (f32)(pp_ld_f32(((((u32)((0x80151CE8u + (u32)(pp_ld_s32((_fp + 0))) * 80u)))) + 88 /*TrackLen.unk58*/))))); });
                                            }
                                    }
                            }
                        else
                            {
                                for (pp_st_s32((_fp + 0), 0); (pp_ld_s32((_fp + 0)) < ((s32)(pp_ld_s16((m2 + 2018 /*Model.unk7E2*/))))); ({ u32 _t6 = (_fp + 0); s32 _o = pp_ld_s32(_t6); s32 _n = (s32)(_o + 1); pp_st_s32(_t6, _n); _o; }))
                                    {
                                        ({ u32 _t7 = (gc + 256 /*Car.unk100*/); pp_st_f32(_t7, (f32)((f32)pp_ld_f32(_t7) + (f32)(pp_ld_f32(((((u32)((0x80151CE8u + (u32)(pp_ld_s32((_fp + 0))) * 80u)))) + 88 /*TrackLen.unk58*/))))); });
                                    }
                            }
                        ({ u32 _t8 = (gc + 256 /*Car.unk100*/); pp_st_f32(_t8, (f32)((f32)pp_ld_f32(_t8) + (f32)(pp_call_f(0x800BA00Cu, "ii", "audio_channel_alloc", 2, pp_ai((u32)(((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16((m + 2018 /*Model.unk7E2*/))) * 80u) + 46 /*Track.unk2E*/)))))), pp_ai((u32)(pp_ld_s32((_fp + 8)))))))); });
                        ({ u32 _t9 = (gc + 256 /*Car.unk100*/); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) + (f32)(best))); });
                    }
            }
    }
}

PPRet pp_thunk_race_distance_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_distance_update();
    return r;
}
const PPPortInfo pp_info_race_distance_update = { "race_distance_update", 0x800ECC18u, "", 'v', 32, pp_thunk_race_distance_update, 'g' };

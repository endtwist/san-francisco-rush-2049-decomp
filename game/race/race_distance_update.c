/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_distance_update
 *   ROM addr : 0x800ECC18   size: 2644 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/world_gravity_apply.c (byte-matched; lock src/blob/world_gravity_apply.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_distance_update.c (see docs/058). */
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
        for (i = 0; i < pp_ld_s8(0x80152744u); i++)
            {
                slot = pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1990 /*Model.slot*/);
                m = 0x8014A250u + (u32)slot * 2056u;
                m2 = 0x8014A250u + (u32)slot * 2056u;
                if ((s32)pp_call_i(0x800CF604u, "i", "race_car_tracked", 1, pp_ai((u32)(s16)slot)))
                    {
                        gc = 0x80152818u + (u32)slot * 952u;
                        if (pp_ld_s8(gc + 239 /*Car.unkEF*/) == 1)
                            {
                                continue;
                            }
                        pp_st_s16(_fp + 16 + 0 * 2u, pp_f2i_s16(pp_ld_f32(m + 556 /*Model.pos*/ + 0 * 4u)));
                        pp_st_s16(_fp + 16 + 1 * 2u, pp_f2i_s16(pp_ld_f32(m + 556 /*Model.pos*/ + 1 * 4u)));
                        pp_st_s16(_fp + 16 + 2 * 2u, pp_f2i_s16(pp_ld_f32(m + 556 /*Model.pos*/ + 2 * 4u)));
                        best = 1.0e20f;
                        pp_st_s32(_fp + 8, 0);
                        pp_st_s32(_fp + 4, -1);
                        end = 5;
                        pp_st_s32(_fp + 0, pp_ld_s16(gc + 254 /*Car.unkFE*/));
                        for (j = 0; j < end; j++)
                            {
                                dx = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 0) * 6u + 0 /*PathPoint.pos*/ + 0 * 2u) - pp_ld_s16(_fp + 16 + 0 * 2u));
                                dy = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 0) * 6u + 0 /*PathPoint.pos*/ + 1 * 2u) - pp_ld_s16(_fp + 16 + 1 * 2u));
                                dz = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 0) * 6u + 0 /*PathPoint.pos*/ + 2 * 2u) - pp_ld_s16(_fp + 16 + 2 * 2u));
                                dist = (dx * dx + dy * dy) + dz * dz;
                                if (dist < best)
                                    {
                                        best = dist;
                                        pp_st_s32(_fp + 8, pp_ld_s32(_fp + 0));
                                    }
                                pp_call_v(0x800B9F60u, "iiii", "race_road_next", 4, pp_ai((u32)-1), pp_ai((u32)pp_ld_s32(_fp + 0)), pp_ai(0), pp_ai(_fp + 0));
                            }
                        if (best > 1.0e4f)
                            {
                                if (pp_ld_s16(gc + 250 /*Car.unkFA*/) >= 0)
                                    {
                                        if (pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*PathGraph.sets*/) + (u32)pp_ld_s16(gc + 250 /*Car.unkFA*/) * 16u + 10 /*PathSet.count*/) - pp_ld_s16(gc + 252 /*Car.unkFC*/) >= 6)
                                            {
                                                end = (s16)(pp_ld_s16(gc + 252 /*Car.unkFC*/) + 5);
                                            }
                                        else
                                            {
                                                end = (s16)pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*PathGraph.sets*/) + (u32)pp_ld_s16(gc + 250 /*Car.unkFA*/) * 16u + 10 /*PathSet.count*/);
                                            }
                                        for (j = pp_ld_s16(gc + 252 /*Car.unkFC*/); j < end; j++)
                                            {
                                                dx = (f32)(pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*PathGraph.sets*/) + (u32)pp_ld_s16(gc + 250 /*Car.unkFA*/) * 16u + 12 /*PathSet.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 0 * 2u) - pp_ld_s16(_fp + 16 + 0 * 2u));
                                                dy = (f32)(pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*PathGraph.sets*/) + (u32)pp_ld_s16(gc + 250 /*Car.unkFA*/) * 16u + 12 /*PathSet.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 1 * 2u) - pp_ld_s16(_fp + 16 + 1 * 2u));
                                                dz = (f32)(pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*PathGraph.sets*/) + (u32)pp_ld_s16(gc + 250 /*Car.unkFA*/) * 16u + 12 /*PathSet.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 2 * 2u) - pp_ld_s16(_fp + 16 + 2 * 2u));
                                                dist = (dx * dx + dy * dy) + dz * dz;
                                                if (dist < best)
                                                    {
                                                        pp_st_s32(_fp + 8, j);
                                                        pp_st_s32(_fp + 4, pp_ld_s16(gc + 250 /*Car.unkFA*/));
                                                        best = dist;
                                                    }
                                            }
                                    }
                                else
                                    if (pp_ld_s16(gc + 254 /*Car.unkFE*/) != pp_ld_s16(gc + 252 /*Car.unkFC*/))
                                        {
                                            end = 5;
                                            pp_st_s32(_fp + 0, pp_ld_s16(gc + 252 /*Car.unkFC*/));
                                            for (j = 0; j < end; j++)
                                                {
                                                    dx = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 0) * 6u + 0 /*PathPoint.pos*/ + 0 * 2u) - pp_ld_s16(_fp + 16 + 0 * 2u));
                                                    dy = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 0) * 6u + 0 /*PathPoint.pos*/ + 1 * 2u) - pp_ld_s16(_fp + 16 + 1 * 2u));
                                                    dz = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 0) * 6u + 0 /*PathPoint.pos*/ + 2 * 2u) - pp_ld_s16(_fp + 16 + 2 * 2u));
                                                    dist = (dx * dx + dy * dy) + dz * dz;
                                                    if (dist < best)
                                                        {
                                                            best = dist;
                                                            pp_st_s32(_fp + 8, pp_ld_s32(_fp + 0));
                                                            pp_st_s32(_fp + 4, -1);
                                                        }
                                                    pp_call_v(0x800B9F60u, "iiii", "race_road_next", 4, pp_ai((u32)-1), pp_ai((u32)pp_ld_s32(_fp + 0)), pp_ai(0), pp_ai(_fp + 0));
                                                }
                                        }
                            }
                        if (best > 4.0e4f)
                            {
                                if (pp_ld_s16(m + 2020 /*Model.unk7E4*/) < pp_ld_s16(m + 2018 /*Model.unk7E2*/))
                                    {
                                        end = (s16)pp_ld_u16(0x801407F0u + 0 /*PathGraph.count*/);
                                    }
                                else
                                    {
                                        end = pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(m + 2020 /*Model.unk7E4*/) * 80u + 46 /*Track.unk2E*/);
                                    }
                                for (j = pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(m + 2018 /*Model.unk7E2*/) * 80u + 46 /*Track.unk2E*/); j < end; j++)
                                    {
                                        dx = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 0 * 2u) - pp_ld_s16(_fp + 16 + 0 * 2u));
                                        dy = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 1 * 2u) - pp_ld_s16(_fp + 16 + 1 * 2u));
                                        dz = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 2 * 2u) - pp_ld_s16(_fp + 16 + 2 * 2u));
                                        dist = (dx * dx + dy * dy) + dz * dz;
                                        if (dist < best)
                                            {
                                                best = dist;
                                                pp_st_s32(_fp + 8, j);
                                                pp_st_s32(_fp + 4, -1);
                                                if (dist <= 1.0e4f)
                                                    {
                                                        break;
                                                    }
                                            }
                                    }
                                if (j == end)
                                    {
                                        for (k = 0; k < pp_ld_u8(0x801407F0u + 8 /*PathGraph.numSets*/); k++)
                                            {
                                                if (pp_ld_u8(pp_ld_u32(0x801407F0u + 12 /*PathGraph.sets*/) + (u32)k * 16u + 0 /*PathSet.type*/) == 2)
                                                    {
                                                        continue;
                                                    }
                                                for (j = 0; j < pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*PathGraph.sets*/) + (u32)k * 16u + 10 /*PathSet.count*/); j++)
                                                    {
                                                        dx = (f32)(pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*PathGraph.sets*/) + (u32)k * 16u + 12 /*PathSet.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 0 * 2u) - pp_ld_s16(_fp + 16 + 0 * 2u));
                                                        dy = (f32)(pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*PathGraph.sets*/) + (u32)k * 16u + 12 /*PathSet.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 1 * 2u) - pp_ld_s16(_fp + 16 + 1 * 2u));
                                                        dz = (f32)(pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*PathGraph.sets*/) + (u32)k * 16u + 12 /*PathSet.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 2 * 2u) - pp_ld_s16(_fp + 16 + 2 * 2u));
                                                        dist = (dx * dx + dy * dy) + dz * dz;
                                                        if (dist < best)
                                                            {
                                                                best = dist;
                                                                pp_st_s32(_fp + 8, j);
                                                                pp_st_s32(_fp + 4, k);
                                                                if (dist <= 2.5e3f)
                                                                    {
                                                                        break;
                                                                    }
                                                            }
                                                    }
                                                if (j < pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*PathGraph.sets*/) + (u32)k * 16u + 10 /*PathSet.count*/))
                                                    {
                                                        break;
                                                    }
                                            }
                                        if (k == pp_ld_u8(0x801407F0u + 8 /*PathGraph.numSets*/))
                                            {
                                                for (j = pp_ld_s16(gc + 254 /*Car.unkFE*/); ; )
                                                    {
                                                        dx = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 0 * 2u) - pp_ld_s16(_fp + 16 + 0 * 2u));
                                                        dy = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 1 * 2u) - pp_ld_s16(_fp + 16 + 1 * 2u));
                                                        dz = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)j * 6u + 0 /*PathPoint.pos*/ + 2 * 2u) - pp_ld_s16(_fp + 16 + 2 * 2u));
                                                        dist = (dx * dx + dy * dy) + dz * dz;
                                                        if (dist < best)
                                                            {
                                                                best = dist;
                                                                pp_st_s32(_fp + 8, j);
                                                                pp_st_s32(_fp + 4, -1);
                                                                if (dist <= 1.0e4f)
                                                                    {
                                                                        break;
                                                                    }
                                                            }
                                                        j++;
                                                        if (j >= pp_ld_u16(0x801407F0u + 0 /*PathGraph.count*/))
                                                            {
                                                                j = 0;
                                                            }
                                                        if (j == pp_ld_s16(gc + 254 /*Car.unkFE*/))
                                                            {
                                                                break;
                                                            }
                                                    }
                                            }
                                    }
                            }
                        pp_st_s16(gc + 250 /*Car.unkFA*/, (s16)pp_ld_s32(_fp + 4));
                        pp_st_s16(gc + 252 /*Car.unkFC*/, (s16)pp_ld_s32(_fp + 8));
                        if (best > 4.0e4f)
                            {
                                continue;
                            }
                        if (pp_ld_s32(_fp + 4) >= 0)
                            {
                                (s32)pp_call_i(0x800D3430u, "iiiii", "race_branch_remap", 5, pp_ai((u32)pp_ld_s32(_fp + 4)), pp_ai((u32)pp_ld_s32(_fp + 8)), pp_ai(_fp + 4), pp_ai(_fp + 8), pp_ai(0));
                            }
                        if (pp_ld_s32(_fp + 8) < pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(m + 2018 /*Model.unk7E2*/) * 80u + 46 /*Track.unk2E*/))
                            {
                                continue;
                            }
                        if (pp_ld_s16(m + 2020 /*Model.unk7E4*/) < pp_ld_s16(m + 2018 /*Model.unk7E2*/))
                            {
                                limit = pp_ld_u16(0x801407F0u + 0 /*PathGraph.count*/);
                            }
                        else
                            {
                                limit = pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(m + 2020 /*Model.unk7E4*/) * 80u + 46 /*Track.unk2E*/);
                            }
                        if (pp_ld_s32(_fp + 8) >= limit)
                            {
                                continue;
                            }
                        pp_st_s16(gc + 254 /*Car.unkFE*/, (s16)pp_ld_s32(_fp + 8));
                        if (pp_ld_s16(gc + 250 /*Car.unkFA*/) >= 0)
                            {
                                best = 0.0f;
                            }
                        else
                            {
                                pp_call_v(0x800B9F60u, "iiii", "race_road_next", 4, pp_ai((u32)-1), pp_ai((u32)pp_ld_s32(_fp + 8)), pp_ai(0), pp_ai(_fp + 12));
                                pp_st_f32(_fp + 24 + 0 * 4u, (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 12) * 6u + 0 /*PathPoint.pos*/ + 0 * 2u) - pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 8) * 6u + 0 /*PathPoint.pos*/ + 0 * 2u)));
                                pp_st_f32(_fp + 24 + 1 * 4u, (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 12) * 6u + 0 /*PathPoint.pos*/ + 1 * 2u) - pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 8) * 6u + 0 /*PathPoint.pos*/ + 1 * 2u)));
                                pp_st_f32(_fp + 24 + 2 * 4u, (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 12) * 6u + 0 /*PathPoint.pos*/ + 2 * 2u) - pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 8) * 6u + 0 /*PathPoint.pos*/ + 2 * 2u)));
                                pp_st_f32(_fp + 24 + 1 * 4u, 0.0f);
                                pp_call_f(0x80098A54u, "i", "vec3_normalize_safe", 1, pp_ai(_fp + 24));
                                pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(m + 556 /*Model.pos*/ + 0 * 4u) - (f32)(s32)pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 8) * 6u + 0 /*PathPoint.pos*/ + 0 * 2u));
                                pp_st_f32(_fp + 36 + 1 * 4u, pp_ld_f32(m + 556 /*Model.pos*/ + 1 * 4u) - (f32)(s32)pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 8) * 6u + 0 /*PathPoint.pos*/ + 1 * 2u));
                                pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(m + 556 /*Model.pos*/ + 2 * 4u) - (f32)(s32)pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*PathGraph.points*/) + (u32)pp_ld_s32(_fp + 8) * 6u + 0 /*PathPoint.pos*/ + 2 * 2u));
                                best = pp_ld_f32(_fp + 36 + 0 * 4u) * pp_ld_f32(_fp + 24 + 0 * 4u) + pp_ld_f32(_fp + 36 + 2 * 4u) * pp_ld_f32(_fp + 24 + 2 * 4u);
                            }
                        pp_st_f32(gc + 256 /*Car.unk100*/, 0.0f);
                        if (pp_ld_s8(m + 2024 /*Model.unk7E8*/) > 0)
                            {
                                pp_st_f32(gc + 256 /*Car.unk100*/, pp_ld_f32(gc + 256 /*Car.unk100*/) + (pp_ld_f32(0x80152800u) + (f32)(pp_ld_s8(m + 2024 /*Model.unk7E8*/) - 1) * pp_ld_f32(0x801543ACu)));
                                last = (s16)(pp_ld_s16(m + 2018 /*Model.unk7E2*/) < pp_ld_s16(0x80151CE8u + 0 * 80u + 4 /*Track.unk4*/) ? (s32)pp_ld_s16(0x80151CE8u + 0 * 80u + 8 /*Track.unk8*/) : (s32)pp_ld_s16(m + 2018 /*Model.unk7E2*/));
                                for (pp_st_s32(_fp + 0, pp_ld_s16(0x80151CE8u + 0 * 80u + 4 /*Track.unk4*/)); pp_ld_s32(_fp + 0) < last; pp_st_s32(_fp + 0, pp_ld_s32(_fp + 0) + 1))
                                    {
                                        pp_st_f32(gc + 256 /*Car.unk100*/, pp_ld_f32(gc + 256 /*Car.unk100*/) + pp_ld_f32(0x80151CE8u + (u32)pp_ld_s32(_fp + 0) * 80u + 88 /*TrackLen.unk58*/));
                                    }
                                if (last != pp_ld_s16(m + 2018 /*Model.unk7E2*/))
                                    {
                                        for (pp_st_s32(_fp + 0, pp_ld_s16(0x80151CE8u + 0 * 80u + 2 /*Track.unk2*/)); pp_ld_s32(_fp + 0) < pp_ld_s16(m2 + 2018 /*Model.unk7E2*/); pp_st_s32(_fp + 0, pp_ld_s32(_fp + 0) + 1))
                                            {
                                                pp_st_f32(gc + 256 /*Car.unk100*/, pp_ld_f32(gc + 256 /*Car.unk100*/) + pp_ld_f32(0x80151CE8u + (u32)pp_ld_s32(_fp + 0) * 80u + 88 /*TrackLen.unk58*/));
                                            }
                                    }
                            }
                        else
                            {
                                for (pp_st_s32(_fp + 0, 0); pp_ld_s32(_fp + 0) < pp_ld_s16(m2 + 2018 /*Model.unk7E2*/); pp_st_s32(_fp + 0, pp_ld_s32(_fp + 0) + 1))
                                    {
                                        pp_st_f32(gc + 256 /*Car.unk100*/, pp_ld_f32(gc + 256 /*Car.unk100*/) + pp_ld_f32(0x80151CE8u + (u32)pp_ld_s32(_fp + 0) * 80u + 88 /*TrackLen.unk58*/));
                                    }
                            }
                        ({ u32 _t8 = gc + 256 /*Car.unk100*/; pp_st_f32(_t8, pp_ld_f32(_t8) + pp_call_f(0x800BA00Cu, "ii", "race_road_length", 2, pp_ai((u32)(s32)pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(m + 2018 /*Model.unk7E2*/) * 80u + 46 /*Track.unk2E*/)), pp_ai((u32)pp_ld_s32(_fp + 8)))); });
                        pp_st_f32(gc + 256 /*Car.unk100*/, pp_ld_f32(gc + 256 /*Car.unk100*/) + best);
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

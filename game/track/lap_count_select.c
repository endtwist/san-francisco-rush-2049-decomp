/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : lap_count_select
 *   ROM addr : 0x800D2928   size: 332 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/lap_count_select.c (byte-matched; lock src/blob/lap_count_select.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/lap_count_select.c (see docs/058). */
#include "pp_rt.h"

void pp_lap_count_select(s32 mode, s32 segment, s32 distance, s32 increment, u32 out_segment, u32 out_distance);

/* lap_count_select @ 0x800D2928: mechanically ported by port.py */
void pp_lap_count_select(s32 mode, s32 segment, s32 distance, s32 increment, u32 out_segment, u32 out_distance)
{
    {
        if (((mode == 0) || (segment < 0)))
            {
                pp_st_s32(out_segment, segment);
                pp_st_s32(out_distance, (distance + increment));
                if (mode)
                    {
                        while ((pp_ld_s32(out_distance) >= ((s32)(pp_ld_u16((0x801407F0u + 0 /*Header.total*/))))))
                            pp_st_s32(out_distance, ((pp_ld_s32(out_distance) + ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*TrackRecord.anchor*/))) * 80u) + 46 /*TrackRecord.total*/))))) - ((s32)(pp_ld_u16((0x801407F0u + 0 /*Header.total*/))))));
                    }
                else
                    {
                        while ((pp_ld_s32(out_distance) >= ((s32)(pp_ld_u16(((0x8012E5E8u + (u32)(segment) * 8u) + 0 /*Count.total*/))))))
                            pp_st_s32(out_distance, ((((s32)(pp_ld_s16((((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*TrackRecord.anchor*/))) * 80u) + 48 /*TrackRecord.first*/) + (u32)(segment) * 2u)))) + pp_ld_s32(out_distance)) - ((s32)(pp_ld_u16(((0x8012E5E8u + (u32)(segment) * 8u) + 0 /*Count.total*/))))));
                    }
            }
        else
            if (((distance + increment) < ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*Header.nodes*/)) + (u32)(segment) * 16u) + 10 /*Descriptor.delta*/))))))
                {
                    pp_st_s32(out_segment, segment);
                    pp_st_s32(out_distance, (distance + increment));
                }
            else
                {
                    pp_lap_count_select(mode, ((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*Header.nodes*/)) + (u32)(segment) * 16u) + 4 /*Descriptor.parent*/)))), ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*Header.nodes*/)) + (u32)(segment) * 16u) + 6 /*Descriptor.end*/)))), ((increment - ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*Header.nodes*/)) + (u32)(segment) * 16u) + 10 /*Descriptor.delta*/))))) + distance), out_segment, out_distance);
                }
    }
}

PPRet pp_thunk_lap_count_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_lap_count_select((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (u32)a[4].v.i, (u32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_lap_count_select = { "lap_count_select", 0x800D2928u, "iiiiii", 'v', 32, pp_thunk_lap_count_select, 'g' };

/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : split_time_display
 *   ROM addr : 0x800D2CDC   size: 240 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/split_time_display.c (byte-matched; lock src/blob/split_time_display.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/split_time_display.c (see docs/058). */
#include "pp_rt.h"

void pp_split_time_display(s32 segment, s32 distance, s32 amount, u32 out_segment, u32 out_distance);

/* split_time_display @ 0x800D2CDC: mechanically ported by port.py */
void pp_split_time_display(s32 segment, s32 distance, s32 amount, u32 out_segment, u32 out_distance)
{
    {
        if ((segment < 0))
            {
                pp_st_s32(out_segment, segment);
                pp_st_s32(out_distance, (distance - amount));
                if ((distance < ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*TrackRecord.anchor*/))) * 80u) + 46 /*TrackRecord.total*/))))))
                    {
                        if ((pp_ld_s32(out_distance) < 0))
                            pp_st_s32(out_distance, 0);
                    }
                else
                    {
                        while ((pp_ld_s32(out_distance) < ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*TrackRecord.anchor*/))) * 80u) + 46 /*TrackRecord.total*/))))))
                            pp_st_s32(out_distance, ((pp_ld_s32(out_distance) + ((s32)(pp_ld_u16((0x801407F0u + 0 /*Header.total*/))))) - ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*TrackRecord.anchor*/))) * 80u) + 46 /*TrackRecord.total*/))))));
                    }
            }
        else
            if ((distance >= amount))
                {
                    pp_st_s32(out_segment, segment);
                    pp_st_s32(out_distance, (distance - amount));
                }
            else
                {
                    pp_split_time_display(((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*Header.nodes*/)) + (u32)(segment) * 16u) + 1 /*Descriptor.previous*/)))), ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*Header.nodes*/)) + (u32)(segment) * 16u) + 2 /*Descriptor.previous_end*/)))), (amount - distance), out_segment, out_distance);
                }
    }
}

PPRet pp_thunk_split_time_display(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_split_time_display((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_split_time_display = { "split_time_display", 0x800D2CDCu, "iiiii", 'v', 32, pp_thunk_split_time_display, 'g' };

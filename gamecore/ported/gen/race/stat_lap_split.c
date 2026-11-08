/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : stat_lap_split
 *   ROM addr : 0x800FEA00   size: 608 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/stat_lap_split.c (byte-matched; lock src/blob/stat_lap_split.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/stat_lap_split.c (see docs/058). */
#include "pp_rt.h"

s32 pp_stat_lap_split(s32 sound, s32 slot, u32 position, u8 mode);

/* stat_lap_split @ 0x800FEA00: mechanically ported by port.py */
s32 pp_stat_lap_split(s32 sound, s32 slot, u32 position, u8 mode)
{
    PP_FRAME(_fp, 24);
    {
        u32 car = (u32)((0x80152818u + (u32)(slot) * 952u));
        f32 threshold;
        f32 magnitude_squared;
        f32 side_squared;
        f32 forward_squared;
        s32 direction;
        if ((((s32)(pp_ld_s8(0x8010FFC0u))) == 0))
            {
                return (-1);
            }
        if ((((s32)(pp_ld_u8((0x80153E8Fu + (u32)((slot * 8)) * 1u)))) != 6))
            {
                return (-1);
            }
        {
            pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32((position + (u32)(0) * 4u)) - pp_ld_f32(((car + 8 /*GameCar.position*/) + (u32)(0) * 4u))));
            pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (pp_ld_f32((position + (u32)(1) * 4u)) - pp_ld_f32(((car + 8 /*GameCar.position*/) + (u32)(1) * 4u))));
            pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32((position + (u32)(2) * 4u)) - pp_ld_f32(((car + 8 /*GameCar.position*/) + (u32)(2) * 4u))));
        }
        ;
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)(((u32)((_fp + 12))))), pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((car + 44 /*GameCar.matrix*/))))));
        (forward_squared = (f32)((pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)))));
        (side_squared = (f32)((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)))));
        (direction = (s32)(0));
        (magnitude_squared = (f32)((forward_squared + side_squared)));
        if ((magnitude_squared > 0x1.0000000000000p+0f))
            {
                (forward_squared = (f32)((f32)forward_squared * (f32)(((f32)((((pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) >= 0x0.0p+0f) ? 1 : (-1))))))));
                (side_squared = (f32)((f32)side_squared * (f32)(((f32)((((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) >= 0x0.0p+0f) ? 1 : (-1))))))));
                (threshold = (f32)((((0x1.d916880000000p-1f * 0x1.d916880000000p-1f)) * magnitude_squared)));
                if ((threshold < side_squared))
                    {
                        (direction = (s32)(4));
                    }
                else
                    if ((side_squared < (-threshold)))
                        {
                            (direction = (s32)(8));
                        }
                if ((threshold < forward_squared))
                    {
                        (direction = (s32)((s32)direction | (s32)(1)));
                    }
                else
                    if ((forward_squared < (-threshold)))
                        {
                            (direction = (s32)((s32)direction | (s32)(2)));
                        }
            }
        if ((sound == 6))
            {
                return ((s32)(pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(((u32)(sound)))), pp_ai((u32)(((u32)(slot)))), pp_ai((u32)(((u32)(1)))), pp_ai((u32)(mode)), pp_af(0x1.0000000000000p+0f), pp_af(0x0.0p+0f), pp_af(0x0.0p+0f))));
            }
        return ((s32)(pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(((u32)(sound)))), pp_ai((u32)(((u32)(slot)))), pp_ai((u32)(((u32)(1)))), pp_ai((u32)(mode)), pp_af(0x1.0000000000000p+0f), pp_af(((f32)(pp_ld_s16((0x8011F020u + (u32)(direction) * 2u))))), pp_af(((f32)(pp_ld_s16((0x8011F040u + (u32)(direction) * 2u))))))));
    }
}

PPRet pp_thunk_stat_lap_split(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_stat_lap_split((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_stat_lap_split = { "stat_lap_split", 0x800FEA00u, "iiii", 'i', 32, pp_thunk_stat_lap_split, 'g' };

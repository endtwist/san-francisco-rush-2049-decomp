/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F1114
 *   ROM addr : 0x800F1114   size: 252 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/func_800F1114_grp/func_800F1114.c (byte-matched; lock src/blob/groups/func_800F1114_grp/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F1114.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F1114(void);

/* func_800F1114 @ 0x800F1114: mechanically ported by port.py */
void pp_func_800F1114(void)
{
    {
        s32 i;
        if ((pp_ld_u32(0x80146208u) != ((u32)(0))))
            {
                pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai((u32)(pp_ld_u32(0x80146208u))));
                pp_st_u32(0x80146208u, ((u32)(0)));
            }
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
            {
                if ((pp_ld_u32((0x80149418u + (u32)(i) * 4u)) != ((u32)(0))))
                    {
                        pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai((u32)(pp_ld_u32((0x80149418u + (u32)(i) * 4u)))));
                        pp_st_u32((0x80149418u + (u32)(i) * 4u), ((u32)(0)));
                    }
            }
        for ((i = (s32)(0)); (i < 2); (i++))
            {
                if ((pp_ld_u32((0x80149778u + (u32)(i) * 4u)) != ((u32)(0))))
                    {
                        pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai((u32)(pp_ld_u32((0x80149778u + (u32)(i) * 4u)))));
                        pp_st_u32((0x80149778u + (u32)(i) * 4u), ((u32)(0)));
                    }
            }
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                if ((pp_ld_u32((0x80149798u + (u32)(i) * 4u)) != ((u32)(0))))
                    {
                        pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai((u32)(pp_ld_u32((0x80149798u + (u32)(i) * 4u)))));
                        pp_st_u32((0x80149798u + (u32)(i) * 4u), ((u32)(0)));
                    }
            }
        pp_st_u8(0x801148A4u, ((u8)(0)));
        pp_st_s32(0x801174B8u, 8388608);
    }
}

PPRet pp_thunk_func_800F1114(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F1114();
    return r;
}
const PPPortInfo pp_info_func_800F1114 = { "func_800F1114", 0x800F1114u, "", 'v', 32, pp_thunk_func_800F1114, 'g' };

/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F2718
 *   ROM addr : 0x800F2718   size: 368 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/func_800F2718_grp/func_800F2718.c (byte-matched; lock src/blob/groups/func_800F2718_grp/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F2718.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F2718(void);

/* func_800F2718 @ 0x800F2718: mechanically ported by port.py */
void pp_func_800F2718(void)
{
    {
        s32 i;
        s32 done;
        (done = (s32)(1));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
            {
                if ((((s32)(pp_ld_s8((0x80142694u + (u32)(i) * 1u)))) == 1))
                    {
                        if ((((pp_ld_s32(((0x8014A118u + (u32)(i) * 76u) + 4 /*.unk04*/)) & 3)) || ((s32)pp_call_i(0x800015BCu, "i", "viDeadlinePassed", 1, pp_ai((u32)(pp_ld_s32(((0x8014A118u + (u32)(i) * 76u) + 4 /*.unk04*/))))))))
                            {
                                pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)(pp_ld_s32(((0x8014A118u + (u32)(i) * 76u) + 4 /*.unk04*/)))));
                                pp_st_s8((0x80142694u + (u32)(i) * 1u), ((s8)(0)));
                            }
                    }
                else
                    if ((pp_ld_u32((0x80149418u + (u32)(i) * 4u)) != ((u32)(0))))
                        {
                            pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai((u32)(pp_ld_u32((0x80149418u + (u32)(i) * 4u)))));
                            pp_st_u32((0x80149418u + (u32)(i) * 4u), ((u32)(0)));
                        }
            }
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
            {
                if ((((s32)(pp_ld_s8((0x80142694u + (u32)(i) * 1u)))) == 1))
                    {
                        (done = (s32)(0));
                    }
            }
        if ((done == 1))
            {
                if (pp_ld_s8(0x80143CE8u))
                    {
                        pp_call_v(0x800F1210u, "i", "func_800F1210", 1, pp_ai((u32)(2)));
                    }
                else
                    if ((((pp_ld_s32(0x8014A110u) == 0) || (pp_ld_s32(0x8014A110u) == 3)) || (pp_ld_s32(0x8014A110u) == 2)))
                        {
                            pp_call_v(0x800F1210u, "i", "func_800F1210", 1, pp_ai((u32)(3)));
                        }
                    else
                        {
                            pp_call_v(0x800F1210u, "i", "func_800F1210", 1, pp_ai((u32)(0)));
                        }
            }
    }
}

PPRet pp_thunk_func_800F2718(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F2718();
    return r;
}
const PPPortInfo pp_info_func_800F2718 = { "func_800F2718", 0x800F2718u, "", 'v', 32, pp_thunk_func_800F2718, 'g' };

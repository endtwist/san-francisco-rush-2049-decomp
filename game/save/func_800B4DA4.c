/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B4DA4
 *   ROM addr : 0x800B4DA4   size: 196 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B4DA4.c (byte-matched; lock src/blob/func_800B4DA4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B4DA4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B4DA4(s32 arg0);

/* func_800B4DA4 @ 0x800B4DA4: mechanically ported by port.py */
void pp_func_800B4DA4(s32 arg0)
{
    {
        s32 i;
        if ((((s32)(pp_ld_s8(0x80117428u))) == 0))
            {
                pp_st_s8(0x80117428u, ((s8)(1)));
                for ((i = (s32)(0)); (i < 21); (i++))
                    {
                        pp_st_s8((0x80146108u + (u32)(i) * 1u), ((s8)(((s32)pp_call_i(0x800B4B94u, "ii", "reverb_setup", 2, pp_ai((u32)(arg0)), pp_ai((u32)((i & 255))))))));
                    }
                ((s32)pp_call_i(0x80001F2Cu, "ii", "update_viewport", 2, pp_ai((u32)(pp_ld_s8((0x80146108u + (u32)(19) * 1u)))), pp_ai((u32)(pp_ld_s8((0x80146108u + (u32)(20) * 1u))))));
                return;
            }
        for ((i = (s32)(0)); (i < 21); (i++))
            {
                ((s32)pp_call_i(0x800B4818u, "iii", "audio_bus_mix", 3, pp_ai((u32)(arg0)), pp_ai((u32)((i & 255))), pp_ai((u32)(((s32)(pp_ld_s8((0x80146108u + (u32)(i) * 1u))))))));
            }
    }
}

PPRet pp_thunk_func_800B4DA4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B4DA4((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B4DA4 = { "func_800B4DA4", 0x800B4DA4u, "i", 'v', 32, pp_thunk_func_800B4DA4, 'g' };

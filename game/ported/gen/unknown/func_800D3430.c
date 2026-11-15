/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D3430
 *   ROM addr : 0x800D3430   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/dot_entry_dispatch/group.c (byte-matched; lock src/blob/groups/dot_entry_dispatch/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D3430.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800D3430(s32 index, s32 value, u32 out_index, u32 out_value, s32 flags);

/* func_800D3430 @ 0x800D3430: mechanically ported by port.py */
s32 pp_func_800D3430(s32 index, s32 value, u32 out_index, u32 out_value, s32 flags)
{
    {
        if ((flags && ((s32)(pp_ld_u8(((pp_ld_u32(0x801407FCu) + (u32)(index) * 16u) + 0 /*.present*/))))))
            {
                pp_st_s32(out_index, index);
                pp_st_s32(out_value, value);
                return 1;
            }
        return ((s32)pp_call_i(0x800D2FA8u, "iiiiii", "func_800D2FA8", 6, pp_ai((u32)(index)), pp_ai((u32)(value)), pp_ai((u32)(out_index)), pp_ai((u32)(out_value)), pp_ai((u32)(flags)), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_func_800D3430(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800D3430((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D3430 = { "func_800D3430", 0x800D3430u, "iiiii", 'i', 32, pp_thunk_func_800D3430, 'g' };

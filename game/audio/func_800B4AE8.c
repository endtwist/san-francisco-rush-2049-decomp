/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B4AE8
 *   ROM addr : 0x800B4AE8   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_reverb_setup/reverb.c (byte-matched; lock src/blob/groups/frontier_reverb_setup/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/func_800B4AE8.c (see docs/058). */
#include "pp_rt.h"

s8 pp_func_800B4AE8(u32 owner, u8 selector);

/* func_800B4AE8 @ 0x800B4AE8: mechanically ported by port.py */
s8 pp_func_800B4AE8(u32 owner, u8 selector)
{
    {
        u32 fields = pp_ld_u32(pp_ld_u32(pp_ld_u32(owner + 0 /*Owner.object*/) + 44 /*Object.resource*/) + 0 /*Resource.fields*/);
        switch ((s32)selector)
            {
                case 23:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 0 * 1u);
                case 28:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 1 * 1u);
                case 29:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 2 * 1u);
                case 30:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 3 * 1u);
                case 37:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 4 * 1u);
                case 38:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 5 * 1u);
                case 39:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 6 * 1u);
                case 40:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 7 * 1u);
                default:
                    return 0;
            }
    }
}

PPRet pp_thunk_func_800B4AE8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800B4AE8(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B4AE8 = { "func_800B4AE8", 0x800B4AE8u, "ii", 'i', 8, pp_thunk_func_800B4AE8, 'g' };

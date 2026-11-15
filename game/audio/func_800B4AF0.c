/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B4AF0
 *   ROM addr : 0x800B4AF0   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_reverb_setup/reverb.c (byte-matched; lock src/blob/groups/frontier_reverb_setup/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B4AF0.c (see docs/058). */
#include "pp_rt.h"

s8 pp_func_800B4AF0(u32 owner, u8 selector);

/* func_800B4AF0 @ 0x800B4AF0: mechanically ported by port.py */
s8 pp_func_800B4AF0(u32 owner, u8 selector)
{
    {
        u32 fields = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((owner + 0 /*Owner.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.fields*/)));
        switch (((s32)(selector)))
            {
                case 23:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(0) * 1u));
                case 28:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(1) * 1u));
                case 29:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(2) * 1u));
                case 30:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(3) * 1u));
                case 32:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(4) * 1u));
                case 33:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(5) * 1u));
                case 34:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(6) * 1u));
                case 35:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(7) * 1u));
                case 36:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(8) * 1u));
                default:
                    return ((s8)(0));
            }
    }
}

PPRet pp_thunk_func_800B4AF0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800B4AF0((u32)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B4AF0 = { "func_800B4AF0", 0x800B4AF0u, "ii", 'i', 8, pp_thunk_func_800B4AF0, 'g' };

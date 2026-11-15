/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F7A98
 *   ROM addr : 0x800F7A98   size: 392 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F7A98.c (byte-matched; lock src/blob/func_800F7A98.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F7A98.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800F7A98(s32 player, s32 bit);

/* func_800F7A98 @ 0x800F7A98: mechanically ported by port.py */
u32 pp_func_800F7A98(s32 player, s32 bit)
{
    {
        s32 selector;
        u32 p;
        u32 ref;
        u32 data;
        if ((pp_ld_u32(0x801174B4u) & ((u32)(8))))
            return ((u32)(1));
        (selector = (s32)(((s32)(pp_ld_s8(0x8014978Cu)))));
        if (((selector >= 0) && (selector < 6)))
            {
                (p = (u32)((0x8014A118u + (u32)(player) * 76u)));
                (ref = (u32)(pp_ld_u32((p + 72 /*Player76.ref*/))));
                if ((!ref))
                    {
                        return (((u32)(pp_ld_u16(((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((0x80146150u + (u32)(pp_ld_u8((p + 1 /*Player76.index*/))) * 4u)) + 44 /*Car.data*/)) + 0 /*Data.base*/))) + (u32)(232) * 1u)) + (u32)((selector * 96)) * 1u))))))) & ((1u << ((bit) & 31))));
                    }
                (data = (u32)(pp_ld_u32((pp_ld_u32((ref + 0 /*Ref.car*/)) + 44 /*Car.data*/))));
                if ((!data))
                    return ((u32)(1));
                return (((u32)(pp_ld_u16(((u32)((((u32)(((u32)(pp_ld_u32((data + 0 /*Data.base*/))) + (u32)(232) * 1u)) + (u32)((selector * 96)) * 1u))))))) & ((1u << ((bit) & 31))));
            }
        if (((selector >= 14) && (selector < 18)))
            {
                (p = (u32)((0x8014A118u + (u32)(player) * 76u)));
                (ref = (u32)(pp_ld_u32((p + 72 /*Player76.ref*/))));
                if ((!ref))
                    {
                        return (((u32)(pp_ld_u16(((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((0x80146150u + (u32)(pp_ld_u8((p + 1 /*Player76.index*/))) * 4u)) + 44 /*Car.data*/)) + 0 /*Data.base*/))) + (u32)(456) * 1u)) + (u32)((selector * 64)) * 1u))))))) & ((1u << ((bit) & 31))));
                    }
                return (((u32)(pp_ld_u16(((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((ref + 0 /*Ref.car*/)) + 44 /*Car.data*/)) + 0 /*Data.base*/))) + (u32)(456) * 1u)) + (u32)((selector * 64)) * 1u))))))) & ((1u << ((bit) & 31))));
            }
        return ((u32)(1));
    }
}

PPRet pp_thunk_func_800F7A98(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800F7A98((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F7A98 = { "func_800F7A98", 0x800F7A98u, "ii", 'i', 32, pp_thunk_func_800F7A98, 'g' };

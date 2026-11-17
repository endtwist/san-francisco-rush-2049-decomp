/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : track_coin_collected
 *   ROM addr : 0x800F7A98   size: 392 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F7A98.c (byte-matched; lock src/blob/func_800F7A98.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/track_coin_collected.c (see docs/058). */
#include "pp_rt.h"

u32 pp_track_coin_collected(s32 player, s32 bit);

/* track_coin_collected @ 0x800F7A98: mechanically ported by port.py */
u32 pp_track_coin_collected(s32 player, s32 bit)
{
    {
        s32 selector;
        u32 p;
        u32 ref;
        u32 data;
        if (pp_ld_u32(0x801174B4u) & 8)
            return 1;
        selector = pp_ld_s8(0x8014978Cu);
        if (selector >= 0 && selector < 6)
            {
                p = 0x8014A118u + (u32)player * 76u;
                ref = pp_ld_u32(p + 72 /*Player76.ref*/);
                if (!ref)
                    {
                        return pp_ld_u16(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x80146150u + pp_ld_u8(p + 1 /*Player76.index*/) * 4u) + 44 /*Car.data*/) + 0 /*Data.base*/) + 232 * 1u + (u32)(selector * 96) * 1u) & (1u << (bit & 31));
                    }
                data = pp_ld_u32(pp_ld_u32(ref + 0 /*Ref.car*/) + 44 /*Car.data*/);
                if (!data)
                    return 1;
                return pp_ld_u16(pp_ld_u32(data + 0 /*Data.base*/) + 232 * 1u + (u32)(selector * 96) * 1u) & (1u << (bit & 31));
            }
        if (selector >= 14 && selector < 18)
            {
                p = 0x8014A118u + (u32)player * 76u;
                ref = pp_ld_u32(p + 72 /*Player76.ref*/);
                if (!ref)
                    {
                        return pp_ld_u16(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x80146150u + pp_ld_u8(p + 1 /*Player76.index*/) * 4u) + 44 /*Car.data*/) + 0 /*Data.base*/) + 456 * 1u + (u32)(selector * 64) * 1u) & (1u << (bit & 31));
                    }
                return pp_ld_u16(pp_ld_u32(pp_ld_u32(pp_ld_u32(ref + 0 /*Ref.car*/) + 44 /*Car.data*/) + 0 /*Data.base*/) + 456 * 1u + (u32)(selector * 64) * 1u) & (1u << (bit & 31));
            }
        return 1;
    }
}

PPRet pp_thunk_track_coin_collected(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_track_coin_collected((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_coin_collected = { "track_coin_collected", 0x800F7A98u, "ii", 'i', 32, pp_thunk_track_coin_collected, 'g' };

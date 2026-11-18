/*
 * track_coin_collected — tests the saved collected flag of a coin for a player.
 *
 * Returns 1 when HUD flag 8 of 0x801174B4 is set. For the track selector
 * 0x8014978C in 0 to 5 it returns bit "bit" of the u16 at +232 + selector * 96
 * of the player's save data; for 14 to 17 the u16 at +456 + selector * 64.
 * Other selectors return 1. The data comes from the player's reference record
 * (+72 of the 76-byte player entry at 0x8014A118) or, without one, from the
 * car at 0x80146150[index].
 *
 * ROM: 0x800F7A98 (392 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "records.h"

u32 pp_track_coin_collected(s32 player, s32 bit);

/* track_coin_collected @ 0x800F7A98 */
u32 pp_track_coin_collected(s32 player, s32 bit)
{
    {
        s32 selector;
        u32 p;
        u32 ref;
        u32 data;
        if (LD(g_gstate) & 8)
            return 1;
        selector = LD(g_track_index);
        if (selector >= 0 && selector < 6)
            {
                p = 0x8014A118u + (u32)player * 76u;
                ref = pp_ld_u32(p + 72 /*Player76.ref*/);
                if (!ref)
                    {
                        return pp_ld_u16(pp_ld_u32(pp_ld_u32(LD(default_car, pp_ld_u8(p + 1 /*Player76.index*/), object) + 44 /*Car.data*/) + 0 /*Data.base*/) + 232 * 1u + (u32)(selector * 96) * 1u) & (1u << (bit & 31));
                    }
                data = pp_ld_u32(pp_ld_u32(ref + 0 /*Ref.car*/) + 44 /*Car.data*/);
                if (!data)
                    return 1;
                return pp_ld_u16(LDR(ghost_44024, data, base) + 232 * 1u + (u32)(selector * 96) * 1u) & (1u << (bit & 31));
            }
        if (selector >= 14 && selector < 18)
            {
                p = 0x8014A118u + (u32)player * 76u;
                ref = pp_ld_u32(p + 72 /*Player76.ref*/);
                if (!ref)
                    {
                        return pp_ld_u16(pp_ld_u32(pp_ld_u32(LD(default_car, pp_ld_u8(p + 1 /*Player76.index*/), object) + 44 /*Car.data*/) + 0 /*Data.base*/) + 456 * 1u + (u32)(selector * 64) * 1u) & (1u << (bit & 31));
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

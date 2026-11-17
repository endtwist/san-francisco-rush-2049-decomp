/*
 * track_coin_mark_collected — sets a bit in the player's saved track record and saves the profile.
 *
 * Despite its name it does no interpolation. It does nothing while game state bit 3 (value 8) is
 * set. Otherwise, with `player` the slot in the player table at 0x8014A118 and `bit`
 * the bit number, it ORs (1 << bit) into two 16-bit fields (offsets 232 and 808) of
 * the track's 96-byte block when track_index is 0..5, or into one 16-bit field
 * (offset 456) of the track's 64-byte block when track_index is 14..17. The data is
 * reached through the object table at 0x80146150 when the player has no handle, and
 * through the handle's object otherwise; in the handle case it also calls
 * profile_coins_commit(handle, track_index).
 *
 * ROM: 0x800F7C20 (528 bytes)
 */
#include "pp_rt.h"

void pp_track_coin_mark_collected(s32 player, s32 bit);

/* track_coin_mark_collected @ 0x800F7C20 */
void pp_track_coin_mark_collected(s32 player, s32 bit)
{
    {
        u32 record;
        u32 mask;
        if (pp_ld_u32(0x801174B4u) & 8)
            return;
        if (pp_ld_s8(0x8014978Cu) >= 0 && pp_ld_s8(0x8014978Cu) < 6)
            {
                record = 0x8014A118u + (u32)player * 76u;
                if (pp_ld_u32(record + 72 /*Player.handle*/) == 0)
                    {
                        mask = 1u << (bit & 31);
                        ({ u32 _t1 = pp_ld_u32(pp_ld_u32(pp_ld_u32(0x80146150u + pp_ld_u8(record + 1 /*Player.selector*/) * 4u) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(96 * pp_ld_s8(0x8014978Cu)) * 1u + 232 * 1u; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) | mask)); });
                        ({ u32 _t2 = pp_ld_u32(pp_ld_u32(pp_ld_u32(0x80146150u + pp_ld_u8(record + 1 /*Player.selector*/) * 4u) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(96 * pp_ld_s8(0x8014978Cu)) * 1u + 808 * 1u; pp_st_u16(_t2, (u16)(pp_ld_u16(_t2) | mask)); });
                    }
                else
                    if (pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) != 0)
                        {
                            mask = 1u << (bit & 31);
                            ({ u32 _t3 = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(96 * pp_ld_s8(0x8014978Cu)) * 1u + 232 * 1u; pp_st_u16(_t3, (u16)(pp_ld_u16(_t3) | mask)); });
                            ({ u32 _t4 = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(96 * pp_ld_s8(0x8014978Cu)) * 1u + 808 * 1u; pp_st_u16(_t4, (u16)(pp_ld_u16(_t4) | mask)); });
                            pp_call_v(0x800CD798u, "ii", "profile_coins_commit", 2, pp_ai(pp_ld_u32(record + 72 /*Player.handle*/)), pp_ai((u8)pp_ld_s8(0x8014978Cu)));
                        }
            }
        else
            if (pp_ld_s8(0x8014978Cu) >= 14 && pp_ld_s8(0x8014978Cu) < 18)
                {
                    record = 0x8014A118u + (u32)player * 76u;
                    if (pp_ld_u32(record + 72 /*Player.handle*/) == 0)
                        {
                            ({ u32 _t5 = pp_ld_u32(pp_ld_u32(pp_ld_u32(0x80146150u + pp_ld_u8(record + 1 /*Player.selector*/) * 4u) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(64 * pp_ld_s8(0x8014978Cu)) * 1u + 456 * 1u; pp_st_u16(_t5, (u16)(pp_ld_u16(_t5) | (1u << (bit & 31)))); });
                        }
                    else
                        {
                            ({ u32 _t6 = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(64 * pp_ld_s8(0x8014978Cu)) * 1u + 456 * 1u; pp_st_u16(_t6, (u16)(pp_ld_u16(_t6) | (1u << (bit & 31)))); });
                            pp_call_v(0x800CD798u, "ii", "profile_coins_commit", 2, pp_ai(pp_ld_u32(record + 72 /*Player.handle*/)), pp_ai((u8)pp_ld_s8(0x8014978Cu)));
                        }
                }
    }
}

PPRet pp_thunk_track_coin_mark_collected(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_coin_mark_collected((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_coin_mark_collected = { "track_coin_mark_collected", 0x800F7C20u, "ii", 'v', 32, pp_thunk_track_coin_mark_collected, 'g' };

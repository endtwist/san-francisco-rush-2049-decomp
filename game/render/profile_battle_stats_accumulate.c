/*
 * profile_battle_stats_accumulate — adds the finished race to each player's win/count statistics.
 *
 * For every player in the race (count 0x8014A108), in both the saved profile
 * block (found through the player's handle, +1548 bytes plus 12 per entry) and
 * the session copy at 0x80151578, for entry (0x8014978C - 6): adds the other
 * players' entries of the 0x80149428 score matrix (player's row, "others") and
 * the absolute values of the matching column ("absolute"), bumps the count, and
 * bumps the win count when the player is the one in 0x80143F54, shares its team
 * (0x8012E67C) or has 0x80150B68 equal to 1. Finishes by calling
 * profile_stats_commit for the player. Stops at once if a profile has no
 * resource.
 *
 * ROM: 0x800F497C (528 bytes)
 */
#include "pp_rt.h"

void pp_profile_battle_stats_accumulate(void);

void pp_profile_battle_stats_accumulate(void)
{
    {
        s32 player;
        s32 which;
        s32 other;
        s32 value;
        s32 table = pp_ld_s8(0x8014978Cu) - 6;
        u8 refresh;
        u32 record;
        u32 stats;
        for (player = 0; player < pp_ld_s16(0x8014A108u); player++)
            {
                record = 0x8014A118u + (u32)player * 76u;
                if (pp_ld_u32(record + 72 /*Player.handle*/) == 0)
                    pp_st_u32(record + 72 /*Player.handle*/, 0x80146150u + pp_ld_u8(record + 1 /*Player.selector*/) * 4u);
                if (pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) == 0)
                    return;
                for (which = 0; which < 2; which++)
                    {
                        if (which == 0)
                            stats = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(table * 12) * 1u + 1548 * 1u;
                        else
                            stats = 0x80151578u + (u32)table * 12u;
                        for (other = 0; other < pp_ld_s16(0x8014A108u); other++)
                            {
                                if (other != player)
                                    pp_st_u16(stats + 8 /*Stats12.others*/, (u16)(pp_ld_u16(stats + 8 /*Stats12.others*/) + pp_ld_s8(0x80149428u + (u32)player * 4u + (u32)other * 1u)));
                                value = pp_ld_s8(0x80149428u + (u32)other * 4u + (u32)player * 1u);
                                pp_st_u16(stats + 10 /*Stats12.absolute*/, (u16)(pp_ld_u16(stats + 10 /*Stats12.absolute*/) + (value >= 0 ? value : -value)));
                            }
                        pp_st_u16(stats + 4 /*Stats12.count*/, (u16)(pp_ld_u16(stats + 4 /*Stats12.count*/) + 1));
                        if (player == pp_ld_s8(0x80143F54u) || pp_ld_s8(0x8012E67Cu + (u32)player * 1u) == pp_ld_s8(0x8012E67Cu + (u32)pp_ld_s8(0x80143F54u) * 1u) || pp_ld_s8(0x80150B68u + (u32)player * 1u) == 1)
                            pp_st_u16(stats + 6 /*Stats12.wins*/, (u16)(pp_ld_u16(stats + 6 /*Stats12.wins*/) + 1));
                    }
                refresh = (u8)pp_ld_s8(0x8014978Cu);
                pp_call_v(0x800CD8ECu, "ii", "profile_stats_commit", 2, pp_ai(pp_ld_u32(record + 72 /*Player.handle*/)), pp_ai(refresh));
            }
    }
}

PPRet pp_thunk_profile_battle_stats_accumulate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_battle_stats_accumulate();
    return r;
}
const PPPortInfo pp_info_profile_battle_stats_accumulate = { "profile_battle_stats_accumulate", 0x800F497Cu, "", 'v', 32, pp_thunk_profile_battle_stats_accumulate, 'g' };

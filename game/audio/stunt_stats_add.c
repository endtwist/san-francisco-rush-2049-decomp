/*
 * stunt_stats_add — accumulates the per-player live counters into the
 * stunt-arena statistics blocks.
 *
 * For each human player (0x8014A108) it picks the 64-byte block numbered
 * track_index - 14 in two places: the profile data reached through the
 * player's resource (offset +1292) and the session copy at 0x80151410. In
 * both blocks it keeps the maximum of the live "maximum" at +8, the maximum
 * per-frame rate (live total / 0x80140804), the running total, the frame count
 * (+0x80140804 per call), a second 16-bit counter fed from the player record
 * and ten 32-bit counters fed from the live 16-bit ones. After each player it
 * calls profile_stats_commit with the player's resource and track_index. The
 * whole call returns early if a player's resource is not loaded.
 *
 * ROM: 0x800F4D94 (600 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_stunt_stats_add(void);

void pp_stunt_stats_add(void)
{
    {
        s32 player;
        s32 which;
        s32 j;
        s32 offset;
        s32 selector = LD(g_track_index) - 14;
        u32 record;
        u32 live;
        u32 stats;
        u32 value;
        for (player = 0; player < LD(g_num_humans); player++)
            {
                record = 0x8014A118u + (u32)player * 76u;
                offset = selector * 64;
                if (pp_ld_u32(record + 72 /*Player76.handle*/) == 0)
                    pp_st_u32(record + 72 /*Player76.handle*/, 0x80146150u + pp_ld_u8(record + 1 /*Player76.selector*/) * 4u);
                if (pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player76.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) == 0)
                    return;
                live = 0x80152038u + (u32)player * 120u;
                for (which = 0; which < 2; which++)
                    {
                        if (which == 0)
                            stats = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player76.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)offset * 1u + 1292 * 1u;
                        else
                            stats = 0x80151410u + (u32)offset * 1u;
                        if (pp_ld_u32(stats + 4 /*.maximum*/) < pp_ld_u32(live + 8 /*.maximum*/))
                            pp_st_u32(stats + 4 /*.maximum*/, pp_ld_u32(live + 8 /*.maximum*/));
                        value = (u32)pp_div_s32(pp_ld_s32(live + 20 /*.total*/), LD(stunt_rules.time_limit_minutes));
                        if (pp_ld_u32(stats + 8 /*.rate*/) < value)
                            pp_st_u32(stats + 8 /*.rate*/, value);
                        pp_st_u32(stats + 12 /*.total*/, pp_ld_u32(stats + 12 /*.total*/) + (u32)pp_ld_s32(live + 20 /*.total*/));
                        pp_st_u16(stats + 16 /*.frames*/, (u16)(pp_ld_u16(stats + 16 /*.frames*/) + LD(stunt_rules.time_limit_minutes)));
                        pp_st_u16(stats + 18 /*.extra*/, (u16)(pp_ld_u16(stats + 18 /*.extra*/) + pp_ld_u16(record + 64 /*Player76.half64*/)));
                        for (j = 0; j < 10; j++)
                            pp_st_u32(stats + 20 /*.counters*/ + (u32)j * 4u, pp_ld_u32(stats + 20 /*.counters*/ + (u32)j * 4u) + (u32)pp_ld_s16(live + 72 /*.counters*/ + (u32)j * 2u));
                    }
                profile_stats_commit(pp_ld_u32(record + 72 /*Player76.handle*/), (u8)pp_ld_s8(0x8014978Cu));
            }
    }
}

PPRet pp_thunk_stunt_stats_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_stunt_stats_add();
    return r;
}
const PPPortInfo pp_info_stunt_stats_add = { "stunt_stats_add", 0x800F4D94u, "", 'v', 32, pp_thunk_stunt_stats_add, 'g' };

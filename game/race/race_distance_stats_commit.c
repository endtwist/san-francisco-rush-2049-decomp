/*
 * race_distance_stats_commit — adds the distance each local player drove to the track's distance statistics.
 *
 * Despite its name it does not place cars. For each local player (num_humans) it sets
 * the player's handle if unset, adds the race record's distance field (record + 264)
 * divided by 528 to the distance word (offset 88 of a 96-byte track block) in the
 * player's profile data and in the global table at 0x80150F88, and then commits the
 * profile (profile_stats_commit). When the byte at 0x80152570 is set, the track and
 * commit indices are shifted by 6 and 19. It returns early when the player's
 * resource is not loaded.
 *
 * ROM: 0x800F54C0 (544 bytes)
 */
#include "pp_rt.h"

void pp_race_distance_stats_commit(void);

void pp_race_distance_stats_commit(void)
{
    {
        s32 player;
        s32 which;
        s32 table = pp_ld_s8(0x8014978Cu);
        s32 refresh = pp_ld_s8(0x8014978Cu);
        u32 record;
        u32 stats;
        if (pp_ld_s8(0x80152570u))
            {
                table = table + 6;
                refresh = refresh + 19;
            }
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
                            stats = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(table * 96) * 1u + 140 * 1u;
                        else
                            stats = 0x80150F88u + (u32)(table * 96) * 1u;
                        ({ u32 _t1 = stats + 88 * 1u; pp_st_u32(_t1, pp_cv_u32((f32)pp_ld_u32(_t1) + pp_ld_f32(0x80152818u + pp_ld_u8(record + 0 /*Player.index*/) * 952u + 264 /*Model952.distance*/) / 528.0f)); });
                    }
                pp_call_v(0x800CD8ECu, "ii", "profile_stats_commit", 2, pp_ai(pp_ld_u32(record + 72 /*Player.handle*/)), pp_ai((u8)refresh));
            }
    }
}

PPRet pp_thunk_race_distance_stats_commit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_distance_stats_commit();
    return r;
}
const PPPortInfo pp_info_race_distance_stats_commit = { "race_distance_stats_commit", 0x800F54C0u, "", 'v', 32, pp_thunk_race_distance_stats_commit, 'g' };

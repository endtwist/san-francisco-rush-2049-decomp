/*
 * race_stats_commit_mode2 — records each human player's race result into the
 * per-track statistics and best-time tables.
 *
 * For every human player (num_humans) and for both stat sets (the saved
 * profile's record for the current track and a second table at
 * 0x80150F88): if the player's model record is flagged eligible (+239) the
 * race time (+240) is inserted into the five-entry ascending best-time
 * list (a zero entry counts as empty); for the second set the matching
 * rank-holder bytes (0x80151AC0) and handle table (0x80151690) are shifted
 * and updated too. It then adds to the set's counters: races, updates,
 * lap-sample count and sum (0x80144018 / 0x80149A78 per player) and the
 * distance driven (model+264 / 528). Finally profile_stats_commit is
 * called with the player's handle. The track index (track_index) is
 * offset by 6 when 0x80152570 is set, and the commit argument by 19.
 * The name is the original's; the code does not assign drones.
 *
 * ROM: 0x800F4FEC (1236 bytes)
 */
#include "pp_rt.h"

void pp_race_stats_commit_mode2(void);


void pp_race_stats_commit_mode2(void)
{
    {
        s32 player;
        s32 which;
        s32 i;
        s32 j;
        s32 sample;
        s32 table = pp_ld_s8(0x8014978Cu);
        s32 refresh = pp_ld_s8(0x8014978Cu);
        u32 record;
        u32 stats;
        u32 model;
        f32 time;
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
                            stats = 0x80150F88u + (u32)table * 96u;
                        model = 0x80152818u + pp_ld_u8(record + 0 /*Player.index*/) * 952u;
                        if (pp_ld_s8(model + 239 /*Model952.eligible*/))
                            {
                                time = pp_ld_f32(model + 240 /*Model952.time*/);
                                for (i = 0; i < 5; i++)
                                    {
                                        if (pp_ld_f32(stats + 44 /*Stats96.ranks*/ + (u32)i * 4u) == 0.0f || time < pp_ld_f32(stats + 44 /*Stats96.ranks*/ + (u32)i * 4u))
                                            {
                                                for (j = 4; j > i; j--)
                                                    {
                                                        pp_st_f32(stats + 44 /*Stats96.ranks*/ + (u32)j * 4u, pp_ld_f32(stats + 44 /*Stats96.ranks*/ + (u32)(j - 1) * 4u));
                                                        if (which == 1)
                                                            {
                                                                pp_st_s8(0x80151AC0u + (u32)(10 + j) * 1u, pp_ld_s8(0x80151AC0u + (u32)(9 + j) * 1u));
                                                                pp_st_u32(0x80151690u + (u32)table * 60u + 40 /*Ranks60.ranks*/ + (u32)j * 4u, pp_ld_u32(0x80151690u + (u32)table * 60u + 40 /*Ranks60.ranks*/ + (u32)(j - 1) * 4u));
                                                            }
                                                    }
                                                pp_st_f32(stats + 44 /*Stats96.ranks*/ + (u32)i * 4u, time);
                                                if (which == 1)
                                                    {
                                                        pp_st_s8(0x80151AC0u + (u32)(10 + j) * 1u, (s8)player);
                                                        if (pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 8 /*Object.context*/) != 0)
                                                            pp_st_u32(0x80151690u + (u32)table * 60u + 40 /*Ranks60.ranks*/ + (u32)i * 4u, pp_ld_u32(record + 72 /*Player.handle*/));
                                                    }
                                                break;
                                            }
                                    }
                            }
                        pp_st_u16(stats + 70 /*Stats96.count*/, (u16)(pp_ld_u16(stats + 70 /*Stats96.count*/) + 1));
                        pp_st_u16(stats + 84 /*Stats96.updates*/, (u16)(pp_ld_u16(stats + 84 /*Stats96.updates*/) + 1));
                        pp_st_u16(stats + 78 /*Stats96.samples*/, (u16)(pp_ld_u16(stats + 78 /*Stats96.samples*/) + pp_ld_u16(record + 64 /*Player.count*/)));
                        pp_st_u16(stats + 68 /*Stats96.flagged*/, (u16)(pp_ld_u16(stats + 68 /*Stats96.flagged*/) + pp_ld_u8(0x80144018u + (u32)player * 1u)));
                        for (sample = 0; sample < pp_ld_u8(0x80144018u + (u32)player * 1u); sample++)
                            pp_st_f32(stats + 64 /*Stats96.sum*/, pp_ld_f32(stats + 64 /*Stats96.sum*/) + pp_ld_f32(0x80149A78u + (u32)player * 32u + (u32)sample * 4u));
                        pp_st_u32(stats + 88 /*Stats96.distance*/, pp_f2i_u32((f32)pp_ld_u32(stats + 88 /*Stats96.distance*/) + pp_ld_f32(model + 264 /*Model952.distance*/) / 528.0f));
                    }
                pp_call_v(0x800CD8ECu, "ii", "profile_stats_commit", 2, pp_ai(pp_ld_u32(record + 72 /*Player.handle*/)), pp_ai((u8)refresh));
            }
    }
}

PPRet pp_thunk_race_stats_commit_mode2(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_stats_commit_mode2();
    return r;
}
const PPPortInfo pp_info_race_stats_commit_mode2 = { "race_stats_commit_mode2", 0x800F4FECu, "", 'v', 32, pp_thunk_race_stats_commit_mode2, 'g' };

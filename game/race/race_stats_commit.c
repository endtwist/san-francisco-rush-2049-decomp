/*
 * race_stats_commit — end-of-race stats commit.
 *
 * Updates the per-track records and stats in each player's file and in the
 * globals, writes the team results, and marks the file as changed.
 *
 * ROM: 0x800F56E0 (2072 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

void pp_race_stats_commit(void);

void pp_race_stats_commit(void)
{
    {
        s32 course;
        s32 resource_course;
        s32 player;
        s32 phase;
        u32 car;
        s32 lap;
        s32 rank;
        s32 shift;
        f32 mean;
        u32 stats;
        course = LD(g_track_index);
        resource_course = LD(g_track_index);
        if (LD(hhigh))
            {
                course = course + 6;
                resource_course = resource_course + 19;
            }
        for (player = 0; player < LD(g_num_humans); player++)
            {
                if (LD(players, player, handle) == 0)
                    {
                        ST(players, player, handle, 0x80146150u + LD(players, player, port) * 4u);
                    }
                if (pp_ld_u32(pp_ld_u32(LD(players, player, handle)) + 44 /*ResourceRoot.payload*/) == 0)
                    {
                        return;
                    }
                for (phase = 0; phase < 2; phase++)
                    {
                        if (phase == 0)
                            {
                                stats = pp_ld_u32(pp_ld_u32(pp_ld_u32(LD(players, player, handle)) + 44 /*ResourceRoot.payload*/) + 0 /*StatsPayload.data*/) + 140 * 1u + (u32)course * 96u;
                            }
                        else
                            {
                                stats = 0x80150F88u + (u32)course * 96u;
                            }
                        car = 0x80152818u + pp_ld_u8(0x8014A118u + (u32)player * 76u + 0 /*PlayerRecord.car_index*/) * 952u;
                        for (lap = 0; lap < pp_ld_u8(0x80144018u + (u32)player * 1u); lap++)
                            {
                                for (rank = 0; rank < 5; rank++)
                                    {
                                        if (pp_ld_f32(stats + 4 /*RaceStats.samples*/ + (u32)rank * 4u) == 0.0f || pp_ld_f32(0x80149A78u + (u32)player * 32u + (u32)lap * 4u) < pp_ld_f32(stats + 4 /*RaceStats.samples*/ + (u32)rank * 4u))
                                            {
                                                for (shift = 4; shift > rank; shift--)
                                                    {
                                                        pp_st_f32(stats + 4 /*RaceStats.samples*/ + (u32)shift * 4u, pp_ld_f32(stats + 4 /*RaceStats.samples*/ + (u32)(shift - 1) * 4u));
                                                        if (phase == 1)
                                                            {
                                                                ST(places, shift, player, LD(places, shift - 1, player));
                                                                pp_st_u32(0x80151690u + (u32)course * 60u + (u32)shift * 4u, pp_ld_u32(0x80151690u + (u32)course * 60u + (u32)(shift - 1) * 4u));
                                                            }
                                                    }
                                                pp_st_f32(stats + 4 /*RaceStats.samples*/ + (u32)rank * 4u, pp_ld_f32(0x80149A78u + (u32)player * 32u + (u32)lap * 4u));
                                                if (phase == 1)
                                                    {
                                                        ST(places, rank, player, (s8)player);
                                                        if (pp_ld_s32(pp_ld_u32(LD(players, player, handle)) + 8 /*ResourceRoot.enabled*/))
                                                            {
                                                                pp_st_u32(0x80151690u + (u32)course * 60u + (u32)rank * 4u, LD(players, player, handle));
                                                            }
                                                    }
                                                break;
                                            }
                                    }
                            }
                        if (pp_ld_u8(0x80144018u + (u32)player * 1u) > 0)
                            {
                                mean = (f32)0;
                                for (shift = 0; shift < pp_ld_u8(0x80144018u + (u32)player * 1u); shift++)
                                    {
                                        mean = mean + pp_ld_f32(0x80149A78u + (u32)player * 32u + (u32)shift * 4u);
                                    }
                                mean = mean / (f32)(u32)pp_ld_u8(0x80144018u + (u32)player * 1u);
                                for (rank = 0; rank < 5; rank++)
                                    {
                                        if (pp_ld_f32(stats + 24 /*RaceStats.means*/ + (u32)rank * 4u) == 0.0f || mean < pp_ld_f32(stats + 24 /*RaceStats.means*/ + (u32)rank * 4u))
                                            {
                                                for (shift = 4; shift > rank; shift--)
                                                    {
                                                        pp_st_f32(stats + 24 /*RaceStats.means*/ + (u32)shift * 4u, pp_ld_f32(stats + 24 /*RaceStats.means*/ + (u32)(shift - 1) * 4u));
                                                        if (phase == 1)
                                                            {
                                                                ST(places, shift + 5, player, LD(places, shift + 4, player));
                                                                pp_st_u32(0x80151690u + (u32)course * 60u + (u32)(shift + 5) * 4u, pp_ld_u32(0x80151690u + (u32)course * 60u + (u32)(shift + 4) * 4u));
                                                            }
                                                    }
                                                pp_st_f32(stats + 24 /*RaceStats.means*/ + (u32)rank * 4u, mean);
                                                if (phase == 1)
                                                    {
                                                        ST(places, shift + 5, player, (s8)player);
                                                        if (pp_ld_s32(pp_ld_u32(LD(players, player, handle)) + 8 /*ResourceRoot.enabled*/))
                                                            {
                                                                pp_st_u32(0x80151690u + (u32)course * 60u + (u32)(rank + 5) * 4u, LD(players, player, handle));
                                                            }
                                                    }
                                                break;
                                            }
                                    }
                            }
                        if (pp_ld_s8(car + 239 /*CarRecord.finished*/))
                            {
                                pp_st_u16(stats + 70 /*RaceStats.finished_count*/, (u16)(pp_ld_u16(stats + 70 /*RaceStats.finished_count*/) + 1));
                                if (pp_ld_s8(car + 238 /*CarRecord.place*/) == 0 && LD(g_num_cars) >= 2)
                                    {
                                        pp_st_u16(stats + 72 /*RaceStats.first_count*/, (u16)(pp_ld_u16(stats + 72 /*RaceStats.first_count*/) + 1));
                                    }
                                else
                                    if (pp_ld_s8(car + 238 /*CarRecord.place*/) == 1 && LD(g_num_cars) >= 3)
                                        {
                                            pp_st_u16(stats + 74 /*RaceStats.second_count*/, (u16)(pp_ld_u16(stats + 74 /*RaceStats.second_count*/) + 1));
                                        }
                                    else
                                        if (pp_ld_s8(car + 238 /*CarRecord.place*/) == 2 && LD(g_num_cars) >= 4)
                                            {
                                                pp_st_u16(stats + 76 /*RaceStats.third_count*/, (u16)(pp_ld_u16(stats + 76 /*RaceStats.third_count*/) + 1));
                                            }
                                if (LD(elimination_rule))
                                    {
                                        pp_st_u16(stats + 80 /*RaceStats.flag_count*/, (u16)(pp_ld_u16(stats + 80 /*RaceStats.flag_count*/) + 1));
                                        if (LD(total_laps) == pp_ld_u8(0x80144018u + (u32)player * 1u))
                                            {
                                                pp_st_u16(stats + 82 /*RaceStats.flag_all_samples_count*/, (u16)(pp_ld_u16(stats + 82 /*RaceStats.flag_all_samples_count*/) + 1));
                                            }
                                    }
                            }
                        pp_st_u16(stats + 78 /*RaceStats.event_count*/, (u16)(pp_ld_u16(stats + 78 /*RaceStats.event_count*/) + LD(players, player, count)));
                        pp_st_u16(stats + 68 /*RaceStats.sample_count*/, (u16)(pp_ld_u16(stats + 68 /*RaceStats.sample_count*/) + pp_ld_u8(0x80144018u + (u32)player * 1u)));
                        for (shift = 0; shift < pp_ld_u8(0x80144018u + (u32)player * 1u); shift++)
                            {
                                pp_st_f32(stats + 64 /*RaceStats.sample_sum*/, pp_ld_f32(stats + 64 /*RaceStats.sample_sum*/) + pp_ld_f32(0x80149A78u + (u32)player * 32u + (u32)shift * 4u));
                            }
                        ({ u32 _t10 = stats + 88 /*RaceStats.distance*/; STR(ghost_47636, _t10, distance, pp_cv_u32((f32)LDR(ghost_47636, _t10, distance) + pp_ld_f32(car + 264 /*CarRecord.distance*/) / 528.0f)); });
                    }
                profile_stats_commit(LD(players, player, handle), (u8)resource_course);
            }
    }
}

PPRet pp_thunk_race_stats_commit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_stats_commit();
    return r;
}
const PPPortInfo pp_info_race_stats_commit = { "race_stats_commit", 0x800F56E0u, "", 'v', 32, pp_thunk_race_stats_commit, 'g' };

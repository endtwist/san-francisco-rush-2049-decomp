/*
 * records_merge_player — merges a player's saved best times into the global records.
 *
 * Takes a player entry and returns at once if its profile data is missing. For
 * each of 12 tracks and 3 classes, the profile's five saved times (floats at
 * data +140 + track * 96 + 4 + class * 20) are inserted in order into the global
 * top-5 times at 0x80150F88 (same layout); a nonzero time goes in ahead of the
 * first slot that is empty or slower, later slots shift down, and the owner table
 * at 0x80151690 (60 bytes per track, 20 per class) receives the entry pointer
 * for each inserted time.
 *
 * ROM: 0x800C734C (556 bytes)
 */
#include "pp_rt.h"

void pp_records_merge_player(u32 entry);

void pp_records_merge_player(u32 entry)
{
    {
        u32 data;
        s32 i;
        s32 j;
        s32 k;
        s32 m;
        s32 l;
        u32 src;
        u32 times;
        u32 owners;
        if (pp_ld_u32(pp_ld_u32(entry + 0 /*Entry.owner*/) + 44 /*Owner.slot*/) == 0)
            {
                return;
            }
        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(entry + 0 /*Entry.owner*/) + 44 /*Owner.slot*/) + 0 /*SaveSlot.data*/);
        for (i = 0; i < 12; i++)
            {
                for (j = 0; j < 3; j++)
                    {
                        src = data + 140 /*SaveData.tracks*/ + (u32)i * 96u + 4 /*TrackTimes.times*/ + (u32)j * 20u;
                        l = 0;
                        times = 0x80150F88u + (u32)i * 96u + 4 /*TrackTimes.times*/ + (u32)j * 20u;
                        owners = 0x80151690u + (u32)i * 60u + (u32)j * 20u;
                        for (k = 0; k < 5; k++)
                            {
                                if (0.0f < pp_ld_f32(src + (u32)l * 4u))
                                    {
                                        if (0.0f == pp_ld_f32(times + (u32)k * 4u) || pp_ld_f32(src + (u32)l * 4u) < pp_ld_f32(times + (u32)k * 4u))
                                            {
                                                for (m = 4; m > k; m--)
                                                    {
                                                        pp_st_f32(times + (u32)m * 4u, pp_ld_f32(times + (u32)(m - 1) * 4u));
                                                        pp_st_u32(owners + (u32)m * 4u, pp_ld_u32(owners + (u32)(m - 1) * 4u));
                                                    }
                                                pp_st_f32(times + (u32)k * 4u, pp_ld_f32(src + (u32)l * 4u));
                                                pp_st_u32(owners + (u32)m * 4u, entry);
                                                l++;
                                            }
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_records_merge_player(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_records_merge_player(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_records_merge_player = { "records_merge_player", 0x800C734Cu, "i", 'v', 32, pp_thunk_records_merge_player, 'g' };

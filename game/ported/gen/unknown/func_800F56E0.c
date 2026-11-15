/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F56E0
 *   ROM addr : 0x800F56E0   size: 2072 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F56E0.c (byte-matched; lock src/blob/func_800F56E0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F56E0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F56E0(void);

/* func_800F56E0 @ 0x800F56E0: mechanically ported by port.py */
void pp_func_800F56E0(void)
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
        (course = (s32)(((s32)(pp_ld_s8(0x8014978Cu)))));
        (resource_course = (s32)(((s32)(pp_ld_s8(0x8014978Cu)))));
        if (pp_ld_s8(0x80152570u))
            {
                (course = (s32)((s32)course + (s32)(6)));
                (resource_course = (s32)((s32)resource_course + (s32)(19)));
            }
        for ((player = (s32)(0)); (player < ((s32)(pp_ld_s16(0x8014A108u)))); (player++))
            {
                if ((pp_ld_u32(((0x8014A118u + (u32)(player) * 76u) + 72 /*PlayerRecord.resource*/)) == ((u32)(0))))
                    {
                        pp_st_u32(((0x8014A118u + (u32)(player) * 76u) + 72 /*PlayerRecord.resource*/), (0x80146150u + (u32)(pp_ld_u8(((0x8014A118u + (u32)(player) * 76u) + 1 /*PlayerRecord.resource_index*/))) * 4u));
                    }
                if ((pp_ld_u32((pp_ld_u32(pp_ld_u32(((0x8014A118u + (u32)(player) * 76u) + 72 /*PlayerRecord.resource*/))) + 44 /*ResourceRoot.payload*/)) == ((u32)(0))))
                    {
                        return;
                    }
                for ((phase = (s32)(0)); (phase < 2); (phase++))
                    {
                        if ((phase == 0))
                            {
                                (stats = (u32)(((u32)(((u32)((((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32(pp_ld_u32(((0x8014A118u + (u32)(player) * 76u) + 72 /*PlayerRecord.resource*/))) + 44 /*ResourceRoot.payload*/)) + 0 /*StatsPayload.data*/))) + (u32)(140) * 1u))))) + (u32)(course) * 96u)));
                            }
                        else
                            {
                                (stats = (u32)((0x80150F88u + (u32)(course) * 96u)));
                            }
                        (car = (u32)((0x80152818u + (u32)(pp_ld_u8(((0x8014A118u + (u32)(player) * 76u) + 0 /*PlayerRecord.car_index*/))) * 952u)));
                        for ((lap = (s32)(0)); (lap < ((s32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u))))); (lap++))
                            {
                                for ((rank = (s32)(0)); (rank < 5); (rank++))
                                    {
                                        if (((pp_ld_f32(((stats + 4 /*RaceStats.samples*/) + (u32)(rank) * 4u)) == 0x0.0p+0f) || (pp_ld_f32(((0x80149A78u + (u32)(player) * 32u) + (u32)(lap) * 4u)) < pp_ld_f32(((stats + 4 /*RaceStats.samples*/) + (u32)(rank) * 4u)))))
                                            {
                                                for ((shift = (s32)(4)); (shift > rank); (shift--))
                                                    {
                                                        pp_st_f32(((stats + 4 /*RaceStats.samples*/) + (u32)(shift) * 4u), pp_ld_f32(((stats + 4 /*RaceStats.samples*/) + (u32)((shift - 1)) * 4u)));
                                                        if ((phase == 1))
                                                            {
                                                                pp_st_s8((0x80151AC0u + (u32)(shift) * 1u), pp_ld_s8((0x80151AC0u + (u32)((shift - 1)) * 1u)));
                                                                pp_st_u32(((0x80151690u + (u32)(course) * 60u) + (u32)(shift) * 4u), pp_ld_u32(((0x80151690u + (u32)(course) * 60u) + (u32)((shift - 1)) * 4u)));
                                                            }
                                                    }
                                                pp_st_f32(((stats + 4 /*RaceStats.samples*/) + (u32)(rank) * 4u), pp_ld_f32(((0x80149A78u + (u32)(player) * 32u) + (u32)(lap) * 4u)));
                                                if ((phase == 1))
                                                    {
                                                        pp_st_s8((0x80151AC0u + (u32)(rank) * 1u), ((s8)(player)));
                                                        if (pp_ld_s32((pp_ld_u32(pp_ld_u32(((0x8014A118u + (u32)(player) * 76u) + 72 /*PlayerRecord.resource*/))) + 8 /*ResourceRoot.enabled*/)))
                                                            {
                                                                pp_st_u32(((0x80151690u + (u32)(course) * 60u) + (u32)(rank) * 4u), pp_ld_u32(((0x8014A118u + (u32)(player) * 76u) + 72 /*PlayerRecord.resource*/)));
                                                            }
                                                    }
                                                break;
                                            }
                                    }
                            }
                        if ((((s32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u)))) > 0))
                            {
                                (mean = (f32)(((f32)(0))));
                                for ((shift = (s32)(0)); (shift < ((s32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u))))); (shift++))
                                    {
                                        (mean = (f32)((f32)mean + (f32)(pp_ld_f32(((0x80149A78u + (u32)(player) * 32u) + (u32)(shift) * 4u)))));
                                    }
                                (mean = (f32)((f32)mean / (f32)(((f32)(((u32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u)))))))));
                                for ((rank = (s32)(0)); (rank < 5); (rank++))
                                    {
                                        if (((pp_ld_f32(((stats + 24 /*RaceStats.means*/) + (u32)(rank) * 4u)) == 0x0.0p+0f) || (mean < pp_ld_f32(((stats + 24 /*RaceStats.means*/) + (u32)(rank) * 4u)))))
                                            {
                                                for ((shift = (s32)(4)); (shift > rank); (shift--))
                                                    {
                                                        pp_st_f32(((stats + 24 /*RaceStats.means*/) + (u32)(shift) * 4u), pp_ld_f32(((stats + 24 /*RaceStats.means*/) + (u32)((shift - 1)) * 4u)));
                                                        if ((phase == 1))
                                                            {
                                                                pp_st_s8((0x80151AC0u + (u32)((shift + 5)) * 1u), pp_ld_s8((0x80151AC0u + (u32)((shift + 4)) * 1u)));
                                                                pp_st_u32(((0x80151690u + (u32)(course) * 60u) + (u32)((shift + 5)) * 4u), pp_ld_u32(((0x80151690u + (u32)(course) * 60u) + (u32)((shift + 4)) * 4u)));
                                                            }
                                                    }
                                                pp_st_f32(((stats + 24 /*RaceStats.means*/) + (u32)(rank) * 4u), mean);
                                                if ((phase == 1))
                                                    {
                                                        pp_st_s8((0x80151AC0u + (u32)((shift + 5)) * 1u), ((s8)(player)));
                                                        if (pp_ld_s32((pp_ld_u32(pp_ld_u32(((0x8014A118u + (u32)(player) * 76u) + 72 /*PlayerRecord.resource*/))) + 8 /*ResourceRoot.enabled*/)))
                                                            {
                                                                pp_st_u32(((0x80151690u + (u32)(course) * 60u) + (u32)((rank + 5)) * 4u), pp_ld_u32(((0x8014A118u + (u32)(player) * 76u) + 72 /*PlayerRecord.resource*/)));
                                                            }
                                                    }
                                                break;
                                            }
                                    }
                            }
                        if (pp_ld_s8((car + 239 /*CarRecord.finished*/)))
                            {
                                ({ u32 _t1 = (stats + 70 /*RaceStats.finished_count*/); u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; });
                                if (((((s32)(pp_ld_s8((car + 238 /*CarRecord.place*/)))) == 0) && (((s32)(pp_ld_s8(0x80152744u))) >= 2)))
                                    {
                                        ({ u32 _t2 = (stats + 72 /*RaceStats.first_count*/); u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _o; });
                                    }
                                else
                                    if (((((s32)(pp_ld_s8((car + 238 /*CarRecord.place*/)))) == 1) && (((s32)(pp_ld_s8(0x80152744u))) >= 3)))
                                        {
                                            ({ u32 _t3 = (stats + 74 /*RaceStats.second_count*/); u16 _o = pp_ld_u16(_t3); u16 _n = (u16)(_o + 1); pp_st_u16(_t3, _n); _o; });
                                        }
                                    else
                                        if (((((s32)(pp_ld_s8((car + 238 /*CarRecord.place*/)))) == 2) && (((s32)(pp_ld_s8(0x80152744u))) >= 4)))
                                            {
                                                ({ u32 _t4 = (stats + 76 /*RaceStats.third_count*/); u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o + 1); pp_st_u16(_t4, _n); _o; });
                                            }
                                if (pp_ld_s8(0x80142760u))
                                    {
                                        ({ u32 _t5 = (stats + 80 /*RaceStats.flag_count*/); u16 _o = pp_ld_u16(_t5); u16 _n = (u16)(_o + 1); pp_st_u16(_t5, _n); _o; });
                                        if ((((s32)(pp_ld_s16(0x80152734u))) == ((s32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u))))))
                                            {
                                                ({ u32 _t6 = (stats + 82 /*RaceStats.flag_all_samples_count*/); u16 _o = pp_ld_u16(_t6); u16 _n = (u16)(_o + 1); pp_st_u16(_t6, _n); _o; });
                                            }
                                    }
                            }
                        ({ u32 _t7 = (stats + 78 /*RaceStats.event_count*/); pp_st_u16(_t7, (u16)((s32)pp_ld_u16(_t7) + (s32)(((s32)(pp_ld_u16(((0x8014A118u + (u32)(player) * 76u) + 64 /*PlayerRecord.event_count*/))))))); });
                        ({ u32 _t8 = (stats + 68 /*RaceStats.sample_count*/); pp_st_u16(_t8, (u16)((s32)pp_ld_u16(_t8) + (s32)(((s32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u))))))); });
                        for ((shift = (s32)(0)); (shift < ((s32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u))))); (shift++))
                            {
                                ({ u32 _t9 = (stats + 64 /*RaceStats.sample_sum*/); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) + (f32)(pp_ld_f32(((0x80149A78u + (u32)(player) * 32u) + (u32)(shift) * 4u))))); });
                            }
                        ({ u32 _t10 = (stats + 88 /*RaceStats.distance*/); pp_st_u32(_t10, pp_cv_u32((f32)pp_ld_u32(_t10) + (f32)((pp_ld_f32((car + 264 /*CarRecord.distance*/)) / 0x1.0800000000000p+9f)))); });
                    }
                pp_call_v(0x800CD8ECu, "ii", "func_800CD8EC", 2, pp_ai((u32)(pp_ld_u32(((0x8014A118u + (u32)(player) * 76u) + 72 /*PlayerRecord.resource*/)))), pp_ai((u32)(((u8)(resource_course)))));
            }
    }
}

PPRet pp_thunk_func_800F56E0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F56E0();
    return r;
}
const PPPortInfo pp_info_func_800F56E0 = { "func_800F56E0", 0x800F56E0u, "", 'v', 32, pp_thunk_func_800F56E0, 'g' };

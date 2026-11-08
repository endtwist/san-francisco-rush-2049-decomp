/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_countdown_display
 *   ROM addr : 0x800D24C8   size: 1120 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_race_countdown_display/race_countdown_display.c (byte-matched; lock src/blob/groups/frontier_race_countdown_display/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/race_countdown_display.c (see docs/058). */
#include "pp_rt.h"

void pp_race_countdown_display(u32 m, f32 time);
static s32 pp_func_800B61A8(s32 a0, s32 a1, s32 a2, u8 a3);

/* race_countdown_display @ 0x800D24C8: mechanically ported by port.py */
void pp_race_countdown_display(u32 m, f32 time)
{
    {
        s32 old_remaining;
        s32 player;
        u32 link;
        u32 gc;
        s32 completed_lap;
        (completed_lap = (s32)(0));
        (player = (s32)(((s32)(pp_ld_s16((m + 1990 /*Model.slot*/))))));
        pp_st_s16((m + 2018 /*Model.last_cp*/), pp_ld_s16((m + 2020 /*Model.next_cp*/)));
        pp_st_s16((m + 2020 /*Model.next_cp*/), ((s16)(((s32)pp_call_i(0x800B930Cu, "i", "func_800B930C", 1, pp_ai((u32)(((s32)(pp_ld_s16((m + 2018 /*Model.last_cp*/)))))))))));
        if (((((((s32)(pp_ld_s16((m + 2018 /*Model.last_cp*/)))) == ((s32)(pp_ld_s16((0x80151CE8u + 4 /*Track.finish_line*/))))) && ((s32)(pp_ld_s8((m + 2012 /*Model.lap_enabled*/))))) && (pp_ld_s32(0x8014A110u) != 1)) && (!((pp_ld_u32(0x801174B4u) & ((u32)(8)))))))
            {
                ({ u32 _t1 = (m + 2024 /*Model.laps*/); s8 _o = pp_ld_s8(_t1); s8 _n = (s8)(_o + 1); pp_st_s8(_t1, _n); _o; });
                (completed_lap = (s32)(1));
            }
        if (((!pp_ld_s8((m + 2012 /*Model.lap_enabled*/))) && (((s32)(pp_ld_s16((m + 2018 /*Model.last_cp*/)))) == ((s32)(pp_ld_s16((0x80151CE8u + 6 /*Track.before_finish*/)))))))
            {
                pp_st_s8((m + 2012 /*Model.lap_enabled*/), ((s8)(1)));
            }
        (link = (u32)((0x80153E88u + (u32)(player) * 8u)));
        (gc = (u32)((0x80152818u + (u32)(player) * 952u)));
        if ((((s32)(pp_ld_u8((link + 7 /*Player.type*/)))) == 6))
            {
                if (((((s32)(pp_ld_s16((m + 2018 /*Model.last_cp*/)))) == ((s32)(pp_ld_s16((0x80151CE8u + 4 /*Track.finish_line*/))))) && (!((pp_ld_u32(0x801174B4u) & ((u32)(8)))))))
                    {
                        pp_call_v(0x800D2458u, "if", "func_800D2458", 2, pp_ai((u32)(player)), pp_af(time));
                    }
                pp_st_s8(0x80152015u, ((s8)(((((s32)(pp_ld_s16((m + 2020 /*Model.next_cp*/)))) == ((s32)(pp_ld_s16((0x80151CE8u + 4 /*Track.finish_line*/))))) && ((((s32)(pp_ld_s8((m + 2024 /*Model.laps*/)))) + 1) == ((s32)(pp_ld_s16(0x80152734u))))))));
            }
        if (completed_lap)
            {
                pp_call_v(0x800D2054u, "if", "func_800D2054", 2, pp_ai((u32)(((s32)(pp_ld_s16((m + 1990 /*Model.slot*/)))))), pp_af(time));
                if (((((s32)(pp_ld_s8((m + 2024 /*Model.laps*/)))) == ((s32)(pp_ld_s16(0x80152734u)))) && (!pp_ld_s8((gc + 239 /*GameCar.place_locked*/)))))
                    {
                        pp_call_v(0x800D1CE0u, "if", "car_setup_confirm", 2, pp_ai((u32)(((s32)(pp_ld_s16((m + 1990 /*Model.slot*/)))))), pp_af(time));
                    }
                if (((((s32)(pp_ld_u8((link + 7 /*Player.type*/)))) == 6) && (((pp_ld_s32(0x8014A110u) != 2) || (player == 0)))))
                    {
                        (old_remaining = (s32)(((s32)(pp_ld_s8(0x80152014u)))));
                        pp_st_s8(0x80152014u, ((s8)(((((s32)(pp_ld_s8(0x80152014u))) < (((s32)(pp_ld_s16(0x80152734u))) - ((s32)(pp_ld_s8((m + 2024 /*Model.laps*/)))))) ? ((s32)(pp_ld_s8(0x80152014u))) : (((s32)(pp_ld_s16(0x80152734u))) - ((s32)(pp_ld_s8((m + 2024 /*Model.laps*/)))))))));
                        if (((((s32)(pp_ld_s8((m + 2024 /*Model.laps*/)))) == ((s32)(pp_ld_s16(0x80152734u)))) && (((s32)(pp_ld_s8((gc + 239 /*GameCar.place_locked*/)))) != (-1))))
                            {
                                pp_st_s8((0x80110680u + (u32)(player) * 1u), ((s8)(1)));
                                pp_st_f32((0x80110668u + (u32)(player) * 4u), pp_ld_f32(0x8002EB90u));
                                switch (((s32)(pp_ld_s8((gc + 238 /*GameCar.place*/)))))
                                    {
                                        case 0:
                                            pp_func_800B61A8(64, player, 1, ((u8)(1)));
                                        break;
                                        case 1:
                                            pp_func_800B61A8(68, player, 1, ((u8)(1)));
                                        break;
                                        case 2:
                                            pp_func_800B61A8(67, player, 1, ((u8)(1)));
                                        break;
                                        default:
                                            pp_func_800B61A8(65, player, 1, ((u8)(1)));
                                        break;
                                    }
                                pp_st_s8((gc + 776 /*GameCar.finish_a*/), ((s8)(1)));
                                pp_st_s8((gc + 777 /*GameCar.finish_b*/), ((s8)(1)));
                                ({ u32 _t2 = (gc + 785 /*GameCar.flags311*/); pp_st_s8(_t2, (s8)((s32)pp_ld_s8(_t2) | (s32)(1))); });
                                pp_st_f32((gc + 780 /*GameCar.finish_timer*/), 0x0.0p+0f);
                                pp_st_s8((m + 2026 /*Model.finish_a*/), ((s8)(1)));
                                pp_st_s8((m + 2027 /*Model.finish_b*/), ((s8)(1)));
                                ({ u32 _t3 = (m + 2004 /*Model.flags*/); pp_st_u32(_t3, (u32)((u32)pp_ld_u32(_t3) & (u32)(((u32)((~8)))))); });
                            }
                        else
                            if ((old_remaining != ((s32)(pp_ld_s8(0x80152014u)))))
                                {
                                    if ((((s32)(pp_ld_s8(0x80152014u))) == 1))
                                        {
                                            pp_func_800B61A8(74, player, 1, ((u8)(1)));
                                        }
                                    else
                                        {
                                            pp_call_i(0x800D197Cu, "ifiiiii", "car_stats_display", 7, pp_ai((u32)(0)), pp_af(0x1.0000000000000p+1f), pp_ai((u32)(1)), pp_ai((u32)(0)), pp_ai((u32)(2)), pp_ai((u32)((((s32)(pp_ld_s8(0x80152014u))) + 79))), pp_ai((u32)(80)));
                                        }
                                }
                    }
            }
    }
}

PPRet pp_thunk_race_countdown_display(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_countdown_display((u32)a[0].v.i, (f32)a[1].v.f);
    return r;
}
const PPPortInfo pp_info_race_countdown_display = { "race_countdown_display", 0x800D24C8u, "if", 'v', 32, pp_thunk_race_countdown_display, 'g' };

static /* func_800B61A8 @ 0x800B61A8: mechanically ported by port.py */
s32 pp_func_800B61A8(s32 a0, s32 a1, s32 a2, u8 a3)
{
    {
        if ((((s32)(pp_ld_s8(0x8010FFC0u))) == 0))
            {
                return (-1);
            }
        if ((a0 == (-1)))
            {
                return (-1);
            }
        return ((s32)pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai((u32)(a0)), pp_ai((u32)(a1)), pp_ai((u32)(a2)), pp_ai((u32)(a3))));
    }
}

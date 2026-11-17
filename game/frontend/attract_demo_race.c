/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : debug_stats
 *   ROM addr : 0x800FCDF8   size: 532 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/tiny_A166/attract_demo_race.c:debug_stats (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/frontend/attract_demo_race.c. */
#include "pp_rt.h"

void pp_attract_demo_race(s32 start);

/* debug_stats @ 0x800FCDF8: mechanically ported by port.py */
void pp_attract_demo_race(s32 start)
{
    {
        s16 i;
        if (start)
            {
                if (!pp_ld_s8(0x8011415Cu))
                    {
                        pp_st_s8(0x8011415Cu, 1);
                        pp_st_s16(0x80151AD0u, 1);
                        if (!(pp_ld_u32(0x801174B4u) & 33554432))
                            {
                                pp_st_s32(0x8014A110u, 0);
                                pp_call_v(0x800EC190u, "i", "attract_slots_setup", 1, pp_ai((u32)pp_ld_s16(0x80114158u)));
                            }
                    }
                if (!pp_ld_s8(0x80114154u) && (s32)pp_call_i(0x800FB2C8u, "ii", "display_list_flush", 2, pp_ai((u32)(s32)(pp_ld_u32(0x801174B4u) & 8)), pp_ai(0)))
                    {
                        pp_call_v(0x800F8D9Cu, "", "camera_race_setup", 0);
                        pp_call_v(0x800EC0DCu, "", "race_init_helper", 0);
                        pp_call_v(0x800FBE60u, "", "race_go_reset", 0);
                        pp_st_s8(0x80114154u, 1);
                    }
                else
                    if (pp_ld_s8(0x80114154u))
                        {
                            pp_call_v(0x800FA9B4u, "", "race_frame_update", 0);
                        }
            }
        else
            {
                pp_st_s8(0x8011415Cu, 0);
                pp_st_s8(0x80114154u, 0);
                for (i = 0; i < pp_ld_s8(0x80152744u); i++)
                    pp_call_v(0x800D5828u, "i", "car_sound_reset", 1, pp_ai((u32)pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1990 /*ModelSlot.handle*/)));
                pp_call_v(0x800D5798u, "", "players_frame_update", 0);
                pp_call_v(0x800D5374u, "", "snd_listeners_free", 0);
                pp_call_v(0x800D58CCu, "", "records_screen", 0);
                while (pp_ld_u32(0x801391F0u))
                    pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(pp_ld_u32(0x801391F0u)), pp_ai(1));
                pp_call_v(0x800B0580u, "", "poly_pool_reset", 0);
                for (i = 0; i < pp_ld_s8(0x80152744u); i++)
                    pp_call_v(0x800B1F30u, "i", "car_slots_draw", 1, pp_ai((u32)i));
                for (i = 0; i < 4; i++)
                    pp_st_s8(0x8014A118u + (u32)i * 76u + 0 /*InputSlot.index*/, (s8)i);
                if (!(pp_ld_u32(0x801174B4u) & 33554432))
                    pp_call_v(0x800B912Cu, "i", "track_data_release", 1, pp_ai((u32)pp_ld_s8(0x8014978Cu)));
            }
    }
}

PPRet pp_thunk_attract_demo_race(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_attract_demo_race((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_attract_demo_race = { "attract_demo_race", 0x800FCDF8u, "i", 'v', 32, pp_thunk_attract_demo_race, 'g' };

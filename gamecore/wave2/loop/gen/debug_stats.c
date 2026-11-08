/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : debug_stats
 *   ROM addr : 0x800FCDF8   size: 532 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/tiny_A166/debug_stats.c:debug_stats (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/debug_stats.c. */
#include "pp_rt.h"

void pp_debug_stats(s32 start);

/* debug_stats @ 0x800FCDF8: mechanically ported by port.py */
void pp_debug_stats(s32 start)
{
    {
        s16 i;
        if (start)
            {
                if ((!pp_ld_s8(0x8011415Cu)))
                    {
                        pp_st_s8(0x8011415Cu, ((s8)(1)));
                        pp_st_s16(0x80151AD0u, ((s16)(1)));
                        if ((!((pp_ld_u32(0x801174B4u) & ((u32)(33554432))))))
                            {
                                pp_st_s32(0x8014A110u, 0);
                                pp_call_v(0x800EC190u, "i", "func_800EC190", 1, pp_ai((u32)(pp_ld_s16(0x80114158u))));
                            }
                    }
                if (((!pp_ld_s8(0x80114154u)) && ((s32)pp_call_i(0x800FB2C8u, "ii", "display_list_flush", 2, pp_ai((u32)(((s32)((pp_ld_u32(0x801174B4u) & ((u32)(8))))))), pp_ai((u32)(0))))))
                    {
                        pp_call_v(0x800F8D9Cu, "", "camera_race_setup", 0);
                        pp_call_v(0x800EC0DCu, "", "race_init_helper", 0);
                        pp_call_v(0x800FBE60u, "", "func_800FBE60", 0);
                        pp_st_s8(0x80114154u, ((s8)(1)));
                    }
                else
                    if (pp_ld_s8(0x80114154u))
                        {
                            pp_call_v(0x800FA9B4u, "", "render_viewport_init", 0);
                        }
            }
        else
            {
                pp_st_s8(0x8011415Cu, ((s8)(0)));
                pp_st_s8(0x80114154u, ((s8)(0)));
                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s8(0x80152744u)))); (i++))
                    pp_call_v(0x800D5828u, "i", "func_800D5828", 1, pp_ai((u32)(pp_ld_s16(((0x8014A250u + (u32)(i) * 2056u) + 1990 /*ModelSlot.handle*/)))));
                pp_call_v(0x800D5798u, "", "players_frame_update", 0);
                pp_call_v(0x800D5374u, "", "func_800D5374", 0);
                pp_call_v(0x800D58CCu, "", "records_screen", 0);
                while (pp_ld_u32(0x801391F0u))
                    pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(pp_ld_u32(0x801391F0u))), pp_ai((u32)(1)));
                pp_call_v(0x800B0580u, "", "func_800B0580", 0);
                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s8(0x80152744u)))); (i++))
                    pp_call_v(0x800B1F30u, "i", "func_800B1F30", 1, pp_ai((u32)(i)));
                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 4); (i++))
                    pp_st_s8(((0x8014A118u + (u32)(i) * 76u) + 0 /*InputSlot.index*/), ((s8)(i)));
                if ((!((pp_ld_u32(0x801174B4u) & ((u32)(33554432))))))
                    pp_call_v(0x800B912Cu, "i", "func_800B912C", 1, pp_ai((u32)(pp_ld_s8(0x8014978Cu))));
            }
    }
}

PPRet pp_thunk_debug_stats(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_debug_stats((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_debug_stats = { "debug_stats", 0x800FCDF8u, "i", 'v', 32, pp_thunk_debug_stats, 'g' };

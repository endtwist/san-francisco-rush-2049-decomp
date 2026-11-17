/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : debug_collision
 *   ROM addr : 0x800FD024   size: 532 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/codex_state_caller_a166/caller.c : debug_collision (attempt, slice)
 *   oracle   : PASS 12/12 differentials on game/tests/oracle_ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/physics/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_debug_collision(void);

/* debug_collision @ 0x800FD024: mechanically ported by port.py */
void pp_debug_collision(void)
{
    {
        s32 selected;
        if (!pp_ld_s8(0x8011414Cu))
            {
                pp_st_u32(0x80114150u, pp_call_i(0x800B37E8u, "iiii", "NewMultiBlit", 4, pp_ai(0), pp_ai(0), pp_ai(0x80114128u), pp_ai(1)));
                pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(3.0e1f));
                pp_st_s16(0x80114158u, (s16)(pp_ld_s16(0x80114158u) + 1));
                pp_st_s32(0x80138660u, 0);
                if (pp_ld_s16(0x80114158u) >= 6)
                    {
                        pp_st_s32(0x80138660u, 1);
                        pp_st_s16(0x80114158u, 0);
                    }
                if (!pp_ld_s8(0x80156994u) && pp_ld_s16(0x80114158u) >= 5)
                    {
                        pp_st_s32(0x80138660u, 1);
                        pp_st_s16(0x80114158u, 0);
                    }
                pp_st_s8(0x8011414Cu, 1);
                pp_call_v(0x800B6138u, "", "entity_audio_update", 0);
            }
        pp_call_v(0x800FCDF8u, "i", "attract_demo_race", 1, pp_ai(1));
        if (pp_ld_s8(0x80157244u) && pp_ld_s8(0x80114154u))
            {
                if (pp_ld_u32(0x80114150u))
                    {
                        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(pp_ld_u32(0x80114150u)));
                        pp_st_u32(0x80114150u, 0);
                    }
                pp_call_v(0x800FCDF8u, "i", "attract_demo_race", 1, pp_ai(0));
                pp_st_s8(0x8011414Cu, 0);
                pp_st_s32(0x801174B8u, 4);
            }
        else
            if (((pp_ld_u32(0x8015694Cu) & 7) && pp_ld_s8(0x80114154u)) || (s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0))
                {
                    selected = (pp_ld_u32(0x8015694Cu) & 1) != 0;
                    if (pp_ld_u32(0x80114150u))
                        {
                            pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(pp_ld_u32(0x80114150u)));
                            pp_st_u32(0x80114150u, 0);
                        }
                    pp_call_v(0x800FCDF8u, "i", "attract_demo_race", 1, pp_ai(0));
                    pp_st_s8(0x8011414Cu, 0);
                    if (pp_ld_s16(0x80114158u) == 5 && (s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0))
                        {
                            pp_st_s32(0x801174B8u, 2);
                        }
                    else
                        {
                            pp_st_s32(0x801174B8u, 4);
                            if (selected)
                                pp_st_s32(0x801174BCu, 16);
                        }
                }
    }
}

PPRet pp_thunk_debug_collision(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_debug_collision();
    return r;
}
const PPPortInfo pp_info_debug_collision = { "debug_collision", 0x800FD024u, "", 'v', 32, pp_thunk_debug_collision, 'g' };

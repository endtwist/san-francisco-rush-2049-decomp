/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : debug_collision
 *   ROM addr : 0x800FD024   size: 532 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/codex_state_caller_a166/caller.c : debug_collision (attempt, slice)
 *   oracle   : PASS 12/12 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_debug_collision(void);

/* debug_collision @ 0x800FD024: mechanically ported by port.py */
void pp_debug_collision(void)
{
    {
        s32 selected;
        if ((!pp_ld_s8(0x8011414Cu)))
            {
                pp_st_u32(0x80114150u, pp_call_i(0x800B37E8u, "iiii", "sound_control", 4, pp_ai((u32)(((s16)(0)))), pp_ai((u32)(((s16)(0)))), pp_ai((u32)(((u32)(0x80114128u)))), pp_ai((u32)(((s16)(1))))));
                pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(0x1.e000000000000p+4f));
                ({ u32 _t1 = 0x80114158u; s16 _o = pp_ld_s16(_t1); s16 _n = (s16)(_o + 1); pp_st_s16(_t1, _n); _o; });
                pp_st_s32(0x80138660u, 0);
                if ((((s32)(pp_ld_s16(0x80114158u))) >= 6))
                    {
                        pp_st_s32(0x80138660u, 1);
                        pp_st_s16(0x80114158u, ((s16)(0)));
                    }
                if (((!pp_ld_s8(0x80156994u)) && (((s32)(pp_ld_s16(0x80114158u))) >= 5)))
                    {
                        pp_st_s32(0x80138660u, 1);
                        pp_st_s16(0x80114158u, ((s16)(0)));
                    }
                pp_st_s8(0x8011414Cu, ((s8)(1)));
                pp_call_v(0x800B6138u, "", "entity_audio_update", 0);
            }
        pp_call_v(0x800FCDF8u, "i", "debug_stats", 1, pp_ai((u32)(1)));
        if ((((s32)(pp_ld_s8(0x80157244u))) && ((s32)(pp_ld_s8(0x80114154u)))))
            {
                if (pp_ld_u32(0x80114150u))
                    {
                        pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(pp_ld_u32(0x80114150u))));
                        pp_st_u32(0x80114150u, ((u32)(0)));
                    }
                pp_call_v(0x800FCDF8u, "i", "debug_stats", 1, pp_ai((u32)(0)));
                pp_st_s8(0x8011414Cu, ((s8)(0)));
                pp_st_s32(0x801174B8u, 4);
            }
        else
            if ((((((pp_ld_u32(0x8015694Cu) & ((u32)(7)))) && ((s32)(pp_ld_s8(0x80114154u))))) || ((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0))))
                {
                    (selected = (s32)((((pp_ld_u32(0x8015694Cu) & ((u32)(1)))) != ((u32)(0)))));
                    if (pp_ld_u32(0x80114150u))
                        {
                            pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(pp_ld_u32(0x80114150u))));
                            pp_st_u32(0x80114150u, ((u32)(0)));
                        }
                    pp_call_v(0x800FCDF8u, "i", "debug_stats", 1, pp_ai((u32)(0)));
                    pp_st_s8(0x8011414Cu, ((s8)(0)));
                    if (((((s32)(pp_ld_s16(0x80114158u))) == 5) && ((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0))))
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

/*
 * attract_state_run — the attract-mode state: runs the demo race and decides
 * what follows it.
 *
 * On the first call it creates the on-screen element 0x80114150, schedules
 * a tick of 30 and steps a counter (0x80114158, 0..5) that sets 0x80138660
 * to 1 when it wraps (at 5 if 0x80156994 is clear). Every call runs the
 * demo race. When the demo has finished (0x80157244 and 0x80114154), it
 * removes the element, ends the demo and sets the next state (0x801174B8)
 * to 4. A press of a button (0x8015694C bits 0-2, or the deadline) does
 * the same, except that counter 5 with a passed deadline selects state 2;
 * otherwise state 4, and with bit 0 pressed 0x801174BC is set to 16.
 * The name is the original's; nothing here is collision related.
 *
 * ROM: 0x800FD024 (532 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_attract_state_run(void);


void pp_attract_state_run(void)
{
    {
        s32 selected;
        if (!pp_ld_s8(0x8011414Cu))
            {
                pp_st_u32(0x80114150u, NewMultiBlit(0, 0, 0x80114128u, 1));
                viScheduleTick(3.0e1f);
                ST(attract_step, (s16)(LD(attract_step) + 1));
                pp_st_s32(0x80138660u, 0);
                if (LD(attract_step) >= 6)
                    {
                        pp_st_s32(0x80138660u, 1);
                        ST(attract_step, 0);
                    }
                if (!pp_ld_s8(0x80156994u) && LD(attract_step) >= 5)
                    {
                        pp_st_s32(0x80138660u, 1);
                        ST(attract_step, 0);
                    }
                pp_st_s8(0x8011414Cu, 1);
                controller_and_player_input_clear();
            }
        attract_demo_race(1);
        if (LD(g_abort_flag) && pp_ld_s8(0x80114154u))
            {
                if (LD(attract_blit))
                    {
                        RemoveBlit(pp_ld_u32(0x80114150u));
                        ST(attract_blit, 0);
                    }
                attract_demo_race(0);
                pp_st_s8(0x8011414Cu, 0);
                ST(g_gstate_next, 4);
            }
        else
            if (((LD(g_any_edge) & 7) && pp_ld_s8(0x80114154u)) || viDeadlinePassed())
                {
                    selected = (LD(g_any_edge) & 1) != 0;
                    if (LD(attract_blit))
                        {
                            RemoveBlit(pp_ld_u32(0x80114150u));
                            ST(attract_blit, 0);
                        }
                    attract_demo_race(0);
                    pp_st_s8(0x8011414Cu, 0);
                    if (LD(attract_step) == 5 && viDeadlinePassed())
                        {
                            ST(g_gstate_next, 2);
                        }
                    else
                        {
                            ST(g_gstate_next, 4);
                            if (selected)
                                pp_st_s32(0x801174BCu, 16);
                        }
                }
    }
}

PPRet pp_thunk_attract_state_run(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_attract_state_run();
    return r;
}
const PPPortInfo pp_info_attract_state_run = { "attract_state_run", 0x800FD024u, "", 'v', 32, pp_thunk_attract_state_run, 'g' };

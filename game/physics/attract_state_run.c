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
 * Native: the flags and counters are the roots of the model (attract_run_state.started is the byte at 0x8011414C), attract_blit a Blit pointer, the element's
 * descriptor the root attract_blit_desc (0x80114128). pp_NewMultiBlit, RemoveBlit, bv_deadline_set (the tick start) and pp_viDeadlinePassed are called directly.
 *
 * ROM: 0x800FD024 (532 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
void RemoveBlit(Blit *blit);
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);   /* hud/NewMultiBlit.c */
void bv_deadline_set(f32 secs);   /* boot/boot_vi.c: viScheduleTick */
void pp_attract_demo_race(s32 start);
void controller_and_player_input_clear(void);
s32 pp_viDeadlinePassed(void);   /* runtime/shims/gen/viDeadlinePassed.c */

void attract_state_run(void);

/* attract_state_run @ 0x800FD024 */
void attract_state_run(void)
{
    s32 selected;

    if (!attract_run_state.started) {
        attract_blit = pp_NewMultiBlit(0, 0, &attract_blit_desc, 1);
        bv_deadline_set(3.0e1f);
        attract_step = (s16)(attract_step + 1);
        hints_enabled = 0;
        if (attract_step >= 6) {
            hints_enabled = 1;
            attract_step = 0;
        }
        if (!expansion_pak && attract_step >= 5) {
            hints_enabled = 1;
            attract_step = 0;
        }
        attract_run_state.started = 1;
        controller_and_player_input_clear();
    }
    pp_attract_demo_race(1);
    if (abort_flag && attract_race_running) {
        if (attract_blit) {
            RemoveBlit(attract_blit);
            attract_blit = NULL;
        }
        pp_attract_demo_race(0);
        attract_run_state.started = 0;
        gstate_next = 4;
    } else if (((any_edge & 7) && attract_race_running) || pp_viDeadlinePassed()) {
        selected = (any_edge & 1) != 0;
        if (attract_blit) {
            RemoveBlit(attract_blit);
            attract_blit = NULL;
        }
        pp_attract_demo_race(0);
        attract_run_state.started = 0;
        if (attract_step == 5 && pp_viDeadlinePassed()) {
            gstate_next = 2;
        } else {
            gstate_next = 4;
            if (selected)
                gstate_latch = 16;
        }
    }
}

PPRet pp_thunk_attract_state_run(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    attract_state_run();
    return r;
}
const PPPortInfo pp_info_attract_state_run = { "attract_state_run", 0x800FD024u, "", 'v', 32, pp_thunk_attract_state_run, 'g' };

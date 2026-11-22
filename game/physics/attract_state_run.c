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
 * Native: the flags and counters are the roots of the model (unk_801140F4.unk_58 is the byte at 0x8011414C), attract_blit a Blit pointer; the
 * NewMultiBlit and viScheduleTick stay registry calls with N64 operands (the frame deadline test is pp_viDeadlinePassed, called directly; the descriptor at 0x80114128 is arr_801140F8[4], the blit handle goes through
 * nat_map_n64 / nat_map_host).
 *
 * ROM: 0x800FD024 (532 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#undef RemoveBlit
#undef controller_and_player_input_clear
void RemoveBlit(Blit *blit);
void pp_attract_demo_race(s32 start);
void controller_and_player_input_clear(void);
s32 pp_viDeadlinePassed(void);   /* runtime/shims/gen/viDeadlinePassed.c */
#undef attract_state_run   /* rom_calls.h names the callers' macro; this file defines the function */

void attract_state_run(void);

/* attract_state_run @ 0x800FD024 */
void attract_state_run(void)
{
    s32 selected;

    if (!unk_801140F4.unk_58) {
        attract_blit = (Blit *)nat_map_host(NewMultiBlit(0, 0, nat_map_n64(&arr_801140F8[4]), 1));
        viScheduleTick(3.0e1f);
        attract_step = (s16)(attract_step + 1);
        unk_80138660 = 0;
        if (attract_step >= 6) {
            unk_80138660 = 1;
            attract_step = 0;
        }
        if (!unk_80156994 && attract_step >= 5) {
            unk_80138660 = 1;
            attract_step = 0;
        }
        unk_801140F4.unk_58 = 1;
        controller_and_player_input_clear();
    }
    pp_attract_demo_race(1);
    if (abort_flag && unk_80114154) {
        if (attract_blit) {
            RemoveBlit(attract_blit);
            attract_blit = NULL;
        }
        pp_attract_demo_race(0);
        unk_801140F4.unk_58 = 0;
        gstate_next = 4;
    } else if (((any_edge & 7) && unk_80114154) || pp_viDeadlinePassed()) {
        selected = (any_edge & 1) != 0;
        if (attract_blit) {
            RemoveBlit(attract_blit);
            attract_blit = NULL;
        }
        pp_attract_demo_race(0);
        unk_801140F4.unk_58 = 0;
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

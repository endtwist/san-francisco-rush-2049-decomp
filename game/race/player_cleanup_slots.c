/*
 * player_cleanup_slots — deactivates the players' resource slots.
 *
 * For each of 16 entries it finds the resource slots with ids i + 22 and i + 38
 * and deactivates every one it finds (slot_deactivate).
 *
 * Native: no state of its own (slot ids and the two callee calls through the registry); only the types header changes.
 *
 * ROM: 0x800C90E0 (112 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef player_cleanup_slots   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/types.h"
#include "native/nat.h"
void pp_slot_deactivate(s32 index);
s32 pp_res_slot_find(s32 arg0, s8 arg1);

void player_cleanup_slots(void);

/* player_cleanup_slots @ 0x800C90E0 */
void player_cleanup_slots(void)
{
    s32 i;

    for (i = 0; i != 16; i++) {
        s32 slot = pp_res_slot_find(i + 38, (s8)-1);

        if (slot >= 0)
            pp_slot_deactivate(slot);
        slot = pp_res_slot_find(i + 22, (s8)-1);
        if (slot >= 0)
            pp_slot_deactivate(slot);
    }
}

PPRet pp_thunk_player_cleanup_slots(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    player_cleanup_slots();
    return r;
}
const PPPortInfo pp_info_player_cleanup_slots = { "player_cleanup_slots", 0x800C90E0u, "", 'v', 32, pp_thunk_player_cleanup_slots, 'g' };

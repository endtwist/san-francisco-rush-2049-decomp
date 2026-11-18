/*
 * player_cleanup_slots — deactivates the players' resource slots.
 *
 * For each of 16 entries it finds the resource slots with ids i + 22 and i + 38
 * and deactivates every one it finds (slot_deactivate).
 *
 * ROM: 0x800C90E0 (112 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_player_cleanup_slots(void);

void pp_player_cleanup_slots(void)
{
    s32 i;
    for (i = 0; i != 16; i++) {
        s32 slot = res_slot_find(i + 38, (s8)-1);
        if (slot >= 0)
            slot_deactivate(slot);
        slot = res_slot_find(i + 22, (s8)-1);
        if (slot >= 0)
            slot_deactivate(slot);
    }
}

PPRet pp_thunk_player_cleanup_slots(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_cleanup_slots();
    return r;
}
const PPPortInfo pp_info_player_cleanup_slots = { "player_cleanup_slots", 0x800C90E0u, "", 'v', 32, pp_thunk_player_cleanup_slots, 'g' };

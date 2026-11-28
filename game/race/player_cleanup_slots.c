/*
 * player_cleanup_slots — deactivates the players' resource slots.
 *
 * For each of 16 entries it finds the resource slots with ids i + 22 and i + 38 and deactivates every one it finds (slot_deactivate).
 *
 * ROM: 0x800C90E0 (112 bytes)
 */
#include "native/layout.h"
void pp_slot_deactivate(s32 index);
s32 pp_res_slot_find(s32 arg0, s8 arg1);

void player_cleanup_slots(void);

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

/*
 * scene_cleanup_slots — deactivates the three resource slots with ids 54, 58 and 59.
 *
 * Looks each id up with res_slot_find (default -1) and passes the result to
 * slot_deactivate. Takes no arguments and returns nothing.
 *
 * ROM: 0x800C70BC (84 bytes)
 */
#include "pp_rt.h"
s32 pp_res_slot_find(s32 arg0, s8 arg1);
void pp_slot_deactivate(s32 index);

void pp_scene_cleanup_slots(void);

void pp_scene_cleanup_slots(void)
{
    {
        pp_slot_deactivate(pp_res_slot_find(54, (s8)-1));
        pp_slot_deactivate(pp_res_slot_find(58, (s8)-1));
        pp_slot_deactivate(pp_res_slot_find(59, (s8)-1));
    }
}

/*
 * scene_cleanup_slots — deactivates the three resource slots with ids 54, 58 and 59.
 *
 * Looks each id up with res_slot_find (default -1) and passes the result to
 * slot_deactivate. Takes no arguments and returns nothing.
 *
 * ROM: 0x800C70BC (84 bytes)
 */
#include "pp_rt.h"

void pp_scene_cleanup_slots(void);

void pp_scene_cleanup_slots(void)
{
    {
        pp_call_v(0x800AC840u, "i", "slot_deactivate", 1, pp_ai((u32)(s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai(54), pp_ai((u32)(s8)-1))));
        pp_call_v(0x800AC840u, "i", "slot_deactivate", 1, pp_ai((u32)(s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai(58), pp_ai((u32)(s8)-1))));
        pp_call_v(0x800AC840u, "i", "slot_deactivate", 1, pp_ai((u32)(s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai(59), pp_ai((u32)(s8)-1))));
    }
}

PPRet pp_thunk_scene_cleanup_slots(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_cleanup_slots();
    return r;
}
const PPPortInfo pp_info_scene_cleanup_slots = { "scene_cleanup_slots", 0x800C70BCu, "", 'v', 32, pp_thunk_scene_cleanup_slots, 'g' };

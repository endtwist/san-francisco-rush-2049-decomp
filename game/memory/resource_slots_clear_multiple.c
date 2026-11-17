/*
 * resource_slots_clear_multiple — ensures resources 54, 58, 59 are active.
 *
 * Calls resource_slot_clear for the ids 54, 58 and 59. The file includes a
 * private copy of resource_slot_clear (0x800C9334).
 *
 * ROM: 0x800C937C (48 bytes)
 */
#include "pp_rt.h"

static void pp_resource_slot_clear(s32 id);
void pp_resource_slots_clear_multiple(void);

static /* resource_slot_clear @ 0x800C9334 */
void pp_resource_slot_clear(s32 id)
{
    {
        if ((s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai((u32)id), pp_ai((u32)(s8)-1)) < 0)
            {
                pp_call_v(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai((u32)(s32)pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai((u32)id), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0))));
            }
    }
}

/* resource_slots_clear_multiple @ 0x800C937C */
void pp_resource_slots_clear_multiple(void)
{
    {
        pp_resource_slot_clear(54);
        pp_resource_slot_clear(58);
        pp_resource_slot_clear(59);
    }
}

PPRet pp_thunk_resource_slots_clear_multiple(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_resource_slots_clear_multiple();
    return r;
}
const PPPortInfo pp_info_resource_slots_clear_multiple = { "resource_slots_clear_multiple", 0x800C937Cu, "", 'v', 32, pp_thunk_resource_slots_clear_multiple, 'g' };

/*
 * resource_slot_clear — makes sure a resource is loaded and active.
 *
 * If res_slot_find finds no slot holding the id, it calls res_request(id, 0,
 * 0, 0, 0) to load the resource and then res_slot_activate on the slot it
 * returns. Nothing is cleared.
 *
 * ROM: 0x800C9334 (72 bytes)
 */
#include "pp_rt.h"

void pp_resource_slot_clear(s32 id);

/* resource_slot_clear @ 0x800C9334 */
void pp_resource_slot_clear(s32 id)
{
    {
        if ((s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai((u32)id), pp_ai((u32)(s8)-1)) < 0)
            {
                pp_call_v(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai((u32)(s32)pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai((u32)id), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0))));
            }
    }
}

PPRet pp_thunk_resource_slot_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_resource_slot_clear((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_resource_slot_clear = { "resource_slot_clear", 0x800C9334u, "i", 'v', 32, pp_thunk_resource_slot_clear, 'g' };

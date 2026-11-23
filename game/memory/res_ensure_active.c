/*
 * res_ensure_active — makes sure a resource is loaded and active.
 *
 * If res_slot_find finds no slot holding the id, it calls res_request(id, 0,
 * 0, 0, 0) to load the resource and then res_slot_activate on the slot it
 * returns. Nothing is cleared.
 *
 * ROM: 0x800C9334 (72 bytes)
 * Native: no state of its own; both slot calls and the request stay registry calls until their units are converted.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
void pp_res_slot_activate(s32 index);
s32 bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, Heap *arena);
s32 pp_res_slot_find(s32 arg0, s8 arg1);

void pp_res_ensure_active(s32 id);

/* Makes sure the resource `id` has an active slot: when no slot of any sub-type holds it, requests it and activates the slot. */
void pp_res_ensure_active(s32 id)
{
    if (pp_res_slot_find(id, (s8)-1) < 0)
        pp_res_slot_activate(bsp_resource_request((u32)id, 0, 0, 0, 0));
}

PPRet pp_thunk_res_ensure_active(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_ensure_active((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_ensure_active = { "res_ensure_active", 0x800C9334u, "i", 'v', 32, pp_thunk_res_ensure_active, 'g' };

/*
 * res_ensure_active — makes sure a resource is loaded and active.
 *
 * If res_slot_find finds no slot holding the id, it requests the resource
 * (bsp_resource_request(id, 0, 0, 0, 0)) to load it and then calls res_slot_activate on the slot
 * it returns. Nothing is cleared.
 *
 * ROM: 0x800C9334 (72 bytes)
 */
#include "native/types.h"
void pp_res_slot_activate(s32 index);
s32 bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, Heap *arena);
s32 pp_res_slot_find(s32 id, s8 sub_type);

void pp_res_ensure_active(s32 id);

void pp_res_ensure_active(s32 id)
{
    if (pp_res_slot_find(id, (s8)-1) < 0)
        pp_res_slot_activate(bsp_resource_request((u32)id, 0, 0, 0, 0));
}

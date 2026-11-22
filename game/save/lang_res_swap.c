/*
 * lang_res_swap — re-points a language resource slot from one id to another.
 *
 * If no slot holds resource arg1 yet, finds the slot holding arg0. After
 * waiting for the graphics task count (0x8002EB70) to reach zero, it
 * clears the slot (0x80156D38 + slot * 20), sets its type to arg1 and
 * reloads it with res_slot_type_init and res_load. Does nothing when arg1
 * is already loaded or arg0 has no slot.
 *
 * ROM: 0x800A501C (240 bytes)
 * Native: the resource slot is arr_80156D38[v] (ResSlot: the generated members of the block plus f0, loaded, mode and type, heap_types.spec); a slot outside the 64 is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef res_debug_hook
void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);
#undef res_slot_type_init
void pp_res_slot_type_init(s32 arg0);
#undef res_load
void pp_res_load(s32 index);
s32 pp_res_slot_find(s32 arg0, s8 arg1);

void pp_lang_res_swap(s32 arg0, s32 arg1);

/* The resource slot is arr_80156D38[v] (the extension members f0, loaded, mode and type of heap_types.spec); a slot outside the 64 is a fault. */
void pp_lang_res_swap(s32 arg0, s32 arg1)
{
    s32 v;
    ResSlot *slot;

    if (pp_res_slot_find(arg1, (s8)-1) < 0) {
        v = pp_res_slot_find(arg0, (s8)-1);
        if (v >= 0) {
            if (taskcount != 0) {
                do {
                    pp_spin();   /* ROM: lh / bnel self on the gfx-task count, ended by the scheduler thread */
                } while (taskcount != 0);
            }
            pp_res_debug_hook(v, 1, 1);
            slot = &NAT_AT(arr_80156D38, v);
            slot->f0 = 0;
            slot->loaded = 0;
            slot->type = (u8)arg1;
            slot->mode = 0;
            pp_res_slot_type_init(v);
            pp_res_load(v);
        }
    }
}

PPRet pp_thunk_lang_res_swap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_lang_res_swap((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_lang_res_swap = { "lang_res_swap", 0x800A501Cu, "ii", 'v', 32, pp_thunk_lang_res_swap, 'g' };

/*
 * lang_res_swap — re-points a language resource slot from one id to another.
 *
 * If no slot holds resource `arg1` yet, finds the slot holding `arg0`. After waiting for the graphics task count to reach zero, it
 * clears the slot, sets its type to `arg1` and reloads it with res_slot_type_init and res_load. Does nothing when `arg1` is already
 * loaded or `arg0` has no slot.
 *
 * ROM: 0x800A501C (240 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);
void pp_res_slot_type_init(s32 arg0);
void pp_res_load(s32 index);
s32 pp_res_slot_find(s32 arg0, s8 arg1);

void pp_lang_res_swap(s32 arg0, s32 arg1);

void pp_lang_res_swap(s32 arg0, s32 arg1)
{
    s32 v;
    ResSlot *slot;

    if (pp_res_slot_find(arg1, (s8)-1) < 0) {
        v = pp_res_slot_find(arg0, (s8)-1);
        if (v >= 0) {
            while (taskcount != 0) {
                pp_spin();   /* the scheduler thread ends the wait by finishing the graphics tasks */
            }
            pp_res_debug_hook(v, 1, 1);
            slot = &NAT_AT(res_slots, v);
            slot->f0 = 0;
            slot->loaded = 0;
            slot->type = (u8)arg1;
            slot->mode = 0;
            pp_res_slot_type_init(v);
            pp_res_load(v);
        }
    }
}

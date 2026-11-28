/*
 * res_slot_loaded_get — returns a slot's object-table flag once it is loaded.
 *
 * Returns 0 if the slot has no data word or is not marked loaded; otherwise returns the slot's
 * has_object_tables flag.
 *
 * ROM: 0x80092D80 (76 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "native/layout.h"

s8 pp_res_slot_loaded_get(s32 index);

s8 pp_res_slot_loaded_get(s32 index)
{
    const ResSlot *slot = &ARRAY_AT(res_slots, index);
    if (slot->data == NULL)
        return 0;
    if (slot->loaded == 0)
        return 0;
    return slot->has_object_tables;
}

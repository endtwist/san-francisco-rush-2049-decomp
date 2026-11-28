/*
 * res_slot_type_init — sets a slot's object-table flag from its resource id.
 *
 * Stores res_type_has_object_tables[type] in the slot's has_object_tables flag. If that value is
 * non-zero and the slot index is not below lang.language, lang.language is raised to index + 1. The
 * slot index and the resource type are checked against the 64 slots and the 184 entries of the type
 * table.
 *
 * ROM: 0x800972C4 (88 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "native/layout.h"

void pp_res_slot_type_init(s32 index);

void pp_res_slot_type_init(s32 index)
{
    ResSlot *slot = &ARRAY_AT(res_slots, index);
    slot->has_object_tables = ARRAY_AT(res_type_has_object_tables, slot->type);
    if (slot->has_object_tables != 0) {
        if (!(index < lang.language))
            lang.language = (u8)(index + 1);
    }
}

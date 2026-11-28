/*
 * car_model_slot_init -- resets a car slot record and gives it a data buffer.
 *
 * Clears the slot of car_model_slots[index] (flag, active byte 0, marker byte 0xFF, value 0x8000) and fills its data pointer. With a non-zero data
 * pointer, that is used. Otherwise, when the free-memory query reports less than 512, the slot shares the buffer of the first earlier slot with the
 * same car kind (slots[].model) and copies that slot's three payload bytes; when it reports 512 or more, allocates a new 512-byte block from the heap.
 *
 * The slots are car_model_slots[] (CarModelSlot: flag, active, marker, value, data a CarModelBuf pointer), indexed by the car id 0 .. 51 (the
 * battle car-select screen gives car 41 a slot). The car kinds are slots[] (SlotStatus: model, car_type, tune_3_, variant_4_). An index past
 * either table names what the original's address names there (ARRAY_AT).
 *
 * ROM: 0x800BB02C
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "native/layout.h"
u32 heap_free_bytes(Heap *heap);
#include "native/heap_alloc.h"

void car_model_slot_init(s32 index, s32 kind, CarModelBuf *data);

void car_model_slot_init(s32 index, s32 kind, CarModelBuf *data)
{
    CarModelSlot *slot = &ARRAY_AT(car_model_slots, index);
    s32 i;

    slot->flag = 0;
    slot->active = 0;
    slot->marker = 255;
    slot->value = 32768;
    if (data != NULL) {
        slot->data = data;
    } else if (heap_free_bytes(NULL) < 512) {
        for (i = 0; i < index; i++) {
            if (kind == ARRAY_AT(slots, i).model) {
                slot->data = ARRAY_AT(car_model_slots, i).data;
                ARRAY_AT(slots, index).car_type = ARRAY_AT(slots, i).car_type;
                ARRAY_AT(slots, index).tune_3_ = ARRAY_AT(slots, i).tune_3_;
                ARRAY_AT(slots, index).variant_4_ = ARRAY_AT(slots, i).variant_4_;
                break;
            }
        }
    } else {
        /* the buffer comes from the default game heap (the allocator returns its payload address): it is a CarModelBuf record, the palette
         * car_paint_palette_build writes and the light values car_scene_slots_init writes, as u16 members; the bytes they do not write keep what the
         * block held */
        slot->data = (CarModelBuf *)heap_records_reuse(heap_alloc_payload(NULL, 512), SID_CarModelBuf, 1, 512);   /* the block's bytes as they are (the allocator does not clear) */
    }
}

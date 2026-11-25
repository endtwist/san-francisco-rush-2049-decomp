/*
 * car_model_slot_init -- resets a car slot record and gives it a data buffer.
 *
 * Clears the slot of car_model_slots[index] (flag, active byte 0, marker byte 0xFF, value 0x8000) and fills its data pointer. With a non-zero data
 * pointer, that is used. Otherwise, when the free-memory query reports less than 512, the slot shares the buffer of the first earlier slot with the
 * same car kind (slots[].model) and copies that slot's three payload bytes; when it reports 512 or more, allocates a new 512-byte block from the heap.
 *
 * The slots are car_model_slots[] (CarModelSlot: flag, active, marker, value, data a CarModelBuf pointer); the table starts at index -3 and the
 * index is the car id: -3 .. 51 (the battle car-select screen gives car 41 a slot). The car kinds are slots[] (SlotStatus: model, car_type, tune_3_, variant_4_).
 *
 * ROM: 0x800BB02C
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
u32 pp_heap_free_bytes(u32 heap);
u32 pp_heap_alloc(Heap *heap, u32 size);   /* memory/heap_alloc.c: NULL selects the default heap */

void car_model_slot_init(s32 index, s32 kind, CarModelBuf *data);

void car_model_slot_init(s32 index, s32 kind, CarModelBuf *data)
{
    CarModelSlot *slot = &car_model_slots[NAT_IDX(index + 3, 55)];   /* the table starts at index -3 */
    s32 i;

    slot->flag = 0;
    slot->active = 0;
    slot->marker = 255;
    slot->value = 32768;
    if (data != NULL) {
        slot->data = data;
    } else if (pp_heap_free_bytes(0) < 512) {
        for (i = 0; i < index; i++) {
            if (kind == slots[i].model) {
                slot->data = car_model_slots[NAT_IDX(i + 3, 55)].data;
                slots[index].car_type = slots[i].car_type;
                slots[index].tune_3_ = slots[i].tune_3_;
                slots[index].variant_4_ = slots[i].variant_4_;
                break;
            }
        }
    } else {
        /* the buffer comes from the default game heap (the allocator returns its payload address): it is a CarModelBuf record, the palette
         * car_paint_palette_build writes and the light values car_scene_slots_init writes, as u16 members */
        slot->data = (CarModelBuf *)nat_obj_at(NAT_SID_CarModelBuf, pp_heap_alloc(NULL, 512));
    }
}

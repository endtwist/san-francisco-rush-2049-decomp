/*
 * car_model_slot_init — resets a car slot record and gives it a data
 * buffer.
 *
 * Clears the 24-byte slot at 0x8013FEE0 + 24 * index (flag, active byte
 * 0, marker byte 0xFF, value 0x8000) and fills its data pointer (+20).
 * With a non-zero data pointer, that is used. Otherwise, when the
 * free-memory query (ROM 0x800BAF98) reports less than 512, the slot
 * shares the buffer of the first earlier slot with the same car kind
 * (table 0x80153E88, byte +1) and copies that slot's three payload bytes;
 * when it reports 512 or more, allocates a new 512-byte block from the
 * heap.
 *
 * Native: the slots are car_model_slots[] (CarModelSlot, spec: flag, active, marker, value, data a CarModelBuf pointer; the table
 * starts at index -3, the sessions call with -3 .. 28, from 0x8013FE98), the car kinds slots[] (SlotStatus:
 * model, car_type, tune_3_, variant_4_); the free-memory query and the allocation are ports reached through the registry, the allocation's
 * address becomes the slot's pointer.
 *
 * ROM: 0x800BB02C (276 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef car_model_slot_init   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
u32 pp_heap_free_bytes(u32 heap);

void car_model_slot_init(s32 index, s32 kind, CarModelBuf *data);

/* car_model_slot_init @ 0x800BB02C */
void car_model_slot_init(s32 index, s32 kind, CarModelBuf *data)
{
    CarModelSlot *slot = &car_model_slots[NAT_IDX(index + 3, 32)];   /* the table starts at index -3 */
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
                slot->data = car_model_slots[NAT_IDX(i + 3, 32)].data;
                slots[index].car_type = slots[i].car_type;
                slots[index].tune_3_ = slots[i].tune_3_;
                slots[index].variant_4_ = slots[i].variant_4_;
                break;
            }
        }
    } else {
        /* the buffer comes from the game heap (a port reached through the registry); its address is the pointer */
        slot->data = (CarModelBuf *)nat_map_host((u32)heap_alloc(0, 512));
    }
}

PPRet pp_thunk_car_model_slot_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_model_slot_init((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i ? (CarModelBuf *)nat_map_host(a[2].v.i) : NULL);
    return r;
}
const PPPortInfo pp_info_car_model_slot_init = { "car_model_slot_init", 0x800BB02Cu, "iii", 'v', 32, pp_thunk_car_model_slot_init, 'g' };

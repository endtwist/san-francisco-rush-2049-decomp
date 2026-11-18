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
 * ROM: 0x800BB02C (276 bytes)
 */
#include "pp_rt.h"
#include <assert.h>
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"

void car_model_slot_init(s32 index, s32 kind, u32 data);

void car_model_slot_init(s32 index, s32 kind, u32 data)
{
    s32 i;
    assert(index >= 0 && index < 12);
    arr_8013FEE0[index].flag = 0;
    arr_8013FEE0[index].active = 0;
    arr_8013FEE0[index].marker = 255;
    arr_8013FEE0[index].value = 32768;
    if (data != 0) {
        arr_8013FEE0[index].data = data;
    } else if (heap_free_bytes(0) < 512) {
        for (i = 0; i < index; i++) {
            if (kind == slots[i].model) {
                arr_8013FEE0[index].data = arr_8013FEE0[i].data;
                slots[index].car_type = slots[i].car_type;
                slots[index].tune_3_ = slots[i].tune_3_;
                slots[index].variant_4_ = slots[i].variant_4_;
                break;
            }
        }
    } else {
        arr_8013FEE0[index].data = heap_alloc(0, 512);
    }
}

PPRet pp_thunk_car_model_slot_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_model_slot_init((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_slot_init = { "car_model_slot_init", 0x800BB02Cu, "iii", 'v', 32, pp_thunk_car_model_slot_init, 'g' };

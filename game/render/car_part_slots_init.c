/*
 * car_part_slots_init — sets up the five part slots of a car.
 *
 * Does nothing when debug_flags bit 3 is set. Otherwise fills the five
 * 24-byte slots at car+300: callback (0x8008BD9C, 0x8008BC94, 0x8008BB8C,
 * 0x8008BA84, 0x8008B964), state -1, owner idx and id taken from the
 * player's record at 0x80139320 + idx * 64 (+44, one word per slot).
 *
 * ROM: 0x800AC8D4 (232 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "car_native.h"

void car_part_slots_init(s16 idx);

/* Sets up the five part slots (slots 1 to 5 of the car's table) unless bit 3 of the game state is set: the callback of each (a code address),
 * state -1, the car, and the scene-node id of the part from the car's player record (arr_80139320, words 4 to 8 of its tail). */
void car_part_slots_init(s16 idx)
{
    static const u32 callbacks[5] = { 0x8008BD9Cu, 0x8008BC94u, 0x8008BB8Cu, 0x8008BA84u, 0x8008B964u };
    CarSlot *slots;
    const CarPartSlot *rec;
    s32 k;

    if (gstate & 8)
        return;
    slots = car_slot_table(idx);
    rec = &NAT_AT(car_part_slots, idx);
    for (k = 0; k < 5; k++) {
        slots[1 + k].cb = callbacks[k];
        slots[1 + k].state = -1;
        slots[1 + k].index = idx;
        slots[1 + k].handle = (s16)rec->details_1C_[4 + k];
    }
}

PPRet pp_thunk_car_part_slots_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    car_part_slots_init((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_part_slots_init = { "car_part_slots_init", 0x800AC8D4u, "i", 'v', 32, pp_thunk_car_part_slots_init, 'g' };

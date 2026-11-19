/*
 * car_native.h -- the per-car tables of game/render as the native conversion sees them.
 *
 * The 21 scene-node slots of a car sit in the car record (CarData, 952 bytes, six cars from 0x80152818) from +272, 24 bytes each. They are one
 * root per car in the native state (heap_types.spec, lane r1-B4: car_slots_0 .. car_slots_5), so a car index picks the table; slots 1 to 5 are the
 * five part slots car_part_slots_init sets up. A car is named by its index, never by the N64 address of its record: the address of record c is
 * what the thunks and the calls to functions not yet converted get from the address map.
 */
#ifndef CAR_NATIVE_H
#define CAR_NATIVE_H
#include "native/types.h"
#include "native/nat_bounds.h"

#define CAR_SLOT_COUNT 21
#define CAR_DATA_BASE 0x80152818u
#define CAR_DATA_STRIDE 952u

static inline CarSlot *car_slot_table(s32 car)
{
    switch (nat_index(car, 6, __LINE__)) {
    case 0: return car_slots_0;
    case 1: return car_slots_1;
    case 2: return car_slots_2;
    case 3: return car_slots_3;
    case 4: return car_slots_4;
    default: return car_slots_5;
    }
}

/* thunk side: the index of the car record at an N64 address (a fault when the address is no record of the table) */
static inline s32 car_index_of(u32 n64)
{
    u32 offset = n64 - CAR_DATA_BASE;

    if (offset % CAR_DATA_STRIDE != 0 || offset / CAR_DATA_STRIDE >= 6u)
        pp_fault("car record address outside the table", n64);
    return (s32)(offset / CAR_DATA_STRIDE);
}

/* thunk side: the slot at an N64 address (the table of a car at +272 of its record, 24 bytes per slot) */
static inline CarSlot *car_slot_at(u32 n64)
{
    u32 offset = n64 - CAR_DATA_BASE;
    u32 car = offset / CAR_DATA_STRIDE;
    u32 within = offset % CAR_DATA_STRIDE;

    if (car >= 6u || within < 272u || (within - 272u) % 24u != 0 || (within - 272u) / 24u >= CAR_SLOT_COUNT)
        pp_fault("car slot address outside the tables", n64);
    return &car_slot_table((s32)car)[(within - 272u) / 24u];
}

#endif

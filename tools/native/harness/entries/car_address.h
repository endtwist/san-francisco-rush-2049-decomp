/*
 * car_address.h -- the harness side of the car tables (render/car_native.h): a recorded call names a car record or a car slot by its address;
 * car_index_of and car_slot_at turn that address back into the index or the slot, from the address of the native object.
 */
#ifndef CAR_ADDRESS_H
#define CAR_ADDRESS_H
#include "../tools/native/harness/nat_ser.h"
#include "render/car_native.h"

/* The index of the car record at an N64 address (a fault when the address is no record of the table). */
static inline s32 car_index_of(u32 n64)
{
    u32 first = nat_map_n64(&game_car[0]);
    u32 stride = nat_map_n64(&game_car[1]) - first;
    u32 offset = n64 - first;

    if (n64 < first || offset % stride != 0 || offset / stride >= (u32)CAR_COUNT)
        pp_fault("car record address outside the table", n64);
    return (s32)(offset / stride);
}

/* The slot at an N64 address (a slot of one of the six car tables). */
static inline CarSlot *car_slot_at(u32 n64)
{
    s32 car;

    for (car = 0; car < CAR_COUNT; car++) {
        CarSlot *table = car_slot_table(car);
        u32 first = nat_map_n64(&table[0]);
        u32 stride = nat_map_n64(&table[1]) - first;
        u32 offset = n64 - first;

        if (n64 >= first && offset % stride == 0 && offset / stride < (u32)CAR_SLOT_COUNT)
            return &table[offset / stride];
    }
    pp_fault("car slot address outside the tables", n64);
    return NULL;
}

#endif

/*
 * car_native.h -- the per-car tables of game/render as the native conversion sees them.
 *
 * The 21 scene-node slots of a car sit in the car record (CarData, 952 bytes in the N64 state, six cars) from +272, 24 bytes each. They are one
 * root per car in the native state (heap_types.spec, lane r1-B4: car_slots_0 .. car_slots_5), so a car index picks the table; slots 1 to 5 are the
 * five part slots car_part_slots_init sets up. A car is named by its index, never by the N64 address of its record: the address of record c is
 * what the thunks and the calls to functions not yet converted get from the address map, which the two thunk helpers below read from the model
 * itself (the address of the native object), not from a constant.
 */
#ifndef CAR_NATIVE_H
#define CAR_NATIVE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_callbacks.h"

#define CAR_SLOT_COUNT 21
#define CAR_COUNT 6

/* The callback of a car slot (CarSlot.cb, NULL: none) is a CarSlotFn called with the slot and the operation (0 hides what the slot shows, 1 updates it).
 * The functions the slot initialisers store (a callback whose own signature differs from CarSlotFn is stored as its NAME_cb of nat_callbacks.h): */
void pp_car_spark_bottom_update(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire0(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire1(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire2(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire3(CarSlot *slot, s16 enable);
void pp_anim_state_update(CarSlot *v, s16 op);
void car_shadow_quad_update(CarSlot *v, s16 op);
void car_anim_slot_update(CarSlot *record, s16 mode);
void pp_car_visuals_update(CarSlot *v, s16 op);
void pp_car_draw_cb(CarSlot *ent, s16 alive);

static inline CarSlot *car_slot_table(s32 car)
{
    switch (nat_index(car, CAR_COUNT, __LINE__)) {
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
    u32 first = nat_map_n64(&game_car[0]);
    u32 stride = nat_map_n64(&game_car[1]) - first;
    u32 offset = n64 - first;

    if (n64 < first || offset % stride != 0 || offset / stride >= (u32)CAR_COUNT)
        pp_fault("car record address outside the table", n64);
    return (s32)(offset / stride);
}

/* thunk side: the slot at an N64 address (a slot of one of the six car tables) */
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

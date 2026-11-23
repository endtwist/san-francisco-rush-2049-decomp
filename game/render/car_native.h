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

#define CAR_SLOT_COUNT 21
#define CAR_COUNT 6

/* The callback word of a car slot (CarSlot.cb, 0: none) holds the ROM code address of the slot function, because the state image
 * keeps it that way; these are the values the game writes and the function each one runs (car_slot_callback_run). */
#define CAR_CB_SPARK_BOTTOM   0x8008B964u   /* car_spark_bottom_update */
#define CAR_CB_SPARK_TIRE2    0x8008BA84u   /* car_spark_update_tire2 */
#define CAR_CB_SPARK_TIRE0    0x8008BB8Cu   /* car_spark_update_tire0 */
#define CAR_CB_SPARK_TIRE3    0x8008BC94u   /* car_spark_update_tire3 */
#define CAR_CB_SPARK_TIRE1    0x8008BD9Cu   /* car_spark_update_tire1 */
#define CAR_CB_LIGHT_TEX      0x8008BEA4u   /* car_light_tex_select */
#define CAR_CB_ANIM_STATE     0x8008D93Cu   /* anim_state_update */
#define CAR_CB_SHADOW_QUAD    0x8008D120u   /* car_shadow_quad_update */
#define CAR_CB_PEER_QUAD      0x8008C884u   /* rf_car_quad */
#define CAR_CB_DRAW           0x80093B20u   /* car_draw_cb */
#define CAR_CB_ANIM_SLOT      0x80091874u   /* car_anim_slot_update */
#define CAR_CB_VISUALS_UPDATE 0x800924F4u   /* car_visuals_update */
#define CAR_CB_BATTLE_HUD     0x8038AA8Cu   /* battle_player_hud (battle overlay) */

/* Runs the callback of `slot` with `op` (0 hides what the slot shows); the slot has one (cb != 0). */
void car_slot_callback_run(CarSlot *slot, s16 op);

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

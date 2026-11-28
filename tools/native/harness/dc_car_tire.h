/*
 * dc_car_tire.h -- the harness side of the tire records (native/car_tire.h): the recorded calls pass the N64 address of a tire record inside the car
 * table (cars at 0x8014A250, 2056 bytes a car, the four 92-byte tire records from +0x430); the entry turns it into the car and the tire index.
 */
#ifndef DC_CAR_TIRE_H
#define DC_CAR_TIRE_H
#include "native/car_tire.h"

#define DC_CARS_N64 0x8014A250u     /* ROM: the car table's address in the recorded sessions */

/* the car and tire index of a tire record's address (tire 0 when the address is no tire record) */
static inline Car *car_tire_at(u32 tire_addr, s32 *tire)
{
    u32 rel = tire_addr - DC_CARS_N64;
    u32 off = rel % 2056u - 0x430u;

    *tire = (s32)(off / 92u);
    return &cars[ARRAY_IDX(rel / 2056u, 9)];
}
#endif

/*
 * camera_race_setup — starts the car appearance and effects of each player.
 *
 * For each of the num_cars players, if the player's car record has its data valid flag set and the slot is not marked in car_appearance_applied, it
 * calls car_model_appearance_set(slot, car_type, 1) and marks it. It then calls car_effects_update for the slot. Indices are asserted against
 * the tables (cars 9, marks 8).
 *
 * ROM: 0x800F8D9C (244 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
void car_model_appearance_set(s16 player, u8 mode, s32 apply);
void pp_car_effects_update(s16 player);   /* objects/car_effects_update.c */

void camera_race_setup(void)
{
    s16 i;

    for (i = 0; i < num_cars; i++) {
        s16 slot = ARRAY_AT(cars, i).slot;
        Car *car = &ARRAY_AT(cars, slot);

        if (car->data_valid != 0) {
            if (ARRAY_AT(car_appearance_applied, slot) == 0)
                car_model_appearance_set(slot, car->car_type, 1);
            ARRAY_AT(car_appearance_applied, slot) = 1;
            pp_car_effects_update(slot);
        }
    }
}

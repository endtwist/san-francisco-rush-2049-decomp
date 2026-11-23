/*
 * camera_race_setup — starts the car appearance and effects of each player.
 *
 * For each of the num_cars players, if the player's car record has its data valid flag set and the slot is not marked in car_appearance_applied, it
 * calls car_model_appearance_set(slot, car_type, 1) and marks it. It then calls car_effects_update for the slot. Indices are asserted against
 * the tables (cars 9, marks 8).
 *
 * ROM: 0x800F8D9C (244 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"
void pp_car_model_appearance_set(s16 player, u8 mode, s32 apply);
void pp_car_effects_update(s16 player);   /* objects/car_effects_update.c */

void camera_race_setup(void)
{
    s16 i = 0;

    if (num_cars > 0) {
        do {
            s16 slot = cars[NAT_IDX(i, 9)].slot;
            Car *car = &cars[NAT_IDX(slot, 9)];

            if (car->data_valid_7DD_ != 0) {
                if (car_appearance_applied[NAT_IDX(slot, 8)] == 0)
                    pp_car_model_appearance_set(slot, car->car_type, 1);
                car_appearance_applied[NAT_IDX(slot, 8)] = 1;
                pp_car_effects_update(slot);
            }
            i = (s16)(i + 1);
        } while (i < num_cars);
    }
}

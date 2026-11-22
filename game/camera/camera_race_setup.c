/*
 * camera_race_setup — starts the music tempo and the car effects of each player.
 *
 * For each of the players (count in the byte 0x80152744), if the state byte
 * +2013 of the player's 2056-byte record is set and the player is not marked in
 * 0x801439F8, it calls pp_car_model_appearance_set(slot, byte +8, 1) and marks it. It then
 * calls car_effects_update for the slot.
 *
 * Native: the player count is num_cars, the player records cars[] (slot_7C6 the slot index, data_valid_7DD_ the state byte, car_type) and
 * the marks arr_801439F8[] (8 bytes); the two callees are ports reached through the registry. Indices are asserted (cars 9, marks 8).
 *
 * ROM: 0x800F8D9C (244 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef camera_race_setup   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
void pp_car_model_appearance_set(s16 player, u8 mode, s32 apply);
void pp_car_effects_update(s16 player);   /* objects/car_effects_update.c */

void camera_race_setup(void);

/* camera_race_setup @ 0x800F8D9C */
void camera_race_setup(void)
{
    s16 i = 0;

    if (num_cars > 0) {
        do {
            s16 slot = cars[NAT_IDX(i, 9)].slot_7C6;
            Car *car = &cars[NAT_IDX(slot, 9)];

            if (car->data_valid_7DD_ != 0) {
                if (arr_801439F8[NAT_IDX(slot, 8)] == 0)
                    pp_car_model_appearance_set(slot, car->car_type, 1);
                arr_801439F8[NAT_IDX(slot, 8)] = 1;
                pp_car_effects_update(slot);
            }
            i = (s16)(i + 1);
        } while (i < num_cars);
    }
}

PPRet pp_thunk_camera_race_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    camera_race_setup();
    return r;
}
const PPPortInfo pp_info_camera_race_setup = { "camera_race_setup", 0x800F8D9Cu, "", 'v', 32, pp_thunk_camera_race_setup, 'g' };

/*
 * blink_resurrecting_cars — per-frame blink of cars that have just
 * respawned.
 *
 * For each of the six cars that is in the game and whose player record
 * (0x80152818 + 952 * i, byte +236) is set: while the byte at +777 is 0,
 * counts down the byte at +784. When it goes below 0, steps the blink
 * phase byte (+785): on an odd phase it resets the countdown and clears
 * bit 3 (value 8) of the car's flags word (+2004); otherwise it reloads the
 * countdown from the integer part of the difference between two floats
 * (car +1812 minus player +780): 0 or 1 gives 2, 2 or 3 gives 1, anything
 * else 0. Bit 3 is set again only while the byte at +857 is not positive.
 * If the byte at +777 is set, bit 3 is cleared.
 *
 * ROM: 0x800CFCA8 (324 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void blink_resurrecting_cars(void);

void blink_resurrecting_cars(void)
{
    s16 i;
    for (i = 0; i < 6; i++) {
        Car *car = &cars[i];
        CarData *gc = &game_car[i];
        f32 elapsed;
        if (car->in_game_7C8 == 0)
            continue;
        if (gc->data_valid_EC_ == 0)
            continue;
        if (gc->collidable_309 != 0) {
            car->flags &= ~8;
            continue;
        }
        gc->collide_state_310_ = (s8)(gc->collide_state_310_ - 1);
        elapsed = car->clock - gc->collide_time_30C_;
        if (gc->collide_state_310_ >= 0)
            continue;
        gc->collide_count_311_ = (s8)(gc->collide_count_311_ + 1);
        if (gc->collide_count_311_ & 1) {
            gc->collide_state_310_ = 0;
            car->flags &= ~8;
        } else {
            switch ((u32)pp_f2i_s32(elapsed)) {
            default:
                gc->collide_state_310_ = 0;
                break;
            case 0:
            case 1:
                gc->collide_state_310_ = 2;
                break;
            case 2:
            case 3:
                gc->collide_state_310_ = 1;
                break;
            }
            if (gc->pl_excluded <= 0)
                car->flags |= 8;
        }
    }
}

PPRet pp_thunk_blink_resurrecting_cars(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    blink_resurrecting_cars();
    return r;
}
const PPPortInfo pp_info_blink_resurrecting_cars = { "blink_resurrecting_cars", 0x800CFCA8u, "", 'v', 32, pp_thunk_blink_resurrecting_cars, 'g' };

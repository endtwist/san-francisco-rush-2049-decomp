/*
 * results_order_build — builds the finishing order of the players for the results screen.
 *
 * First formats each of the four cars' times into digits (time_to_digits, the race time for finished cars). Then fills the 6-entry order table 0x80142DB4 with -1 and orders the cars by place (byte +238 of the
 * race records at 0x80152818): human players first at the end of the table, then the active remaining cars, from the last entry backwards.
 *
 * ROM: 0x80105B74 (564 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
s32 pp_time_to_digits(f32 value, u8 *out, u8 format);

s32 pp_results_order_build(s32 arg0);

s32 pp_results_order_build(s32 arg0)
{
    s32 k;
    s16 i;
    s16 j;
    s16 idx;
    s16 num;
    s16 by_place[6];    /* the car slot of each place: the original kept these in its frame */

    (void)arg0;
    for (k = 0; k < 4; k++) {
        const CarData *gc = &game_car[nat_idx(k, 6)];
        /* the digits of car k: an 8-byte string at 0x801439D8 + 8 * k, filled by time_to_digits */
        pp_time_to_digits(gc->place_locked == 1 ? gc->fintime : race_clock, (u8 *)&time_digits[k], 102);
    }
    for (i = 0; i < 6; i++) {
        results_order_slots[i] = -1;
    }
    num = num_cars;
    for (i = 0; i < num; i++) {
        idx = 0;
        for (j = 0; j < num; j++) {
            idx = cars[nat_idx(j, 6)].slot;
            if (i == game_car[nat_idx(idx, 6)].place) {
                break;
            }
        }
        by_place[nat_idx(i, 6)] = idx;
    }
    i = 0;
    for (j = 0; j < local_player_count; j++) {
        results_order_slots[nat_idx(num - j - 1, 6)] = (s8)players[nat_idx(j, 4)].car_slot;    /* raw_0: the slot byte of the player record */
    }
    for (; i < num; i++) {
        idx = by_place[nat_idx(i, 6)];
        if (cars[nat_idx(idx, 6)].kind == 1) {
            results_order_slots[nat_idx(num - j - 1, 6)] = (s8)idx;
            j++;
        }
        if (j == num) {
            break;
        }
    }
    results_order_built = 1;
    return 1;
}

PPRet pp_thunk_results_order_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_results_order_build((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_results_order_build = { "results_order_build", 0x80105B74u, "i", 'i', 32, pp_thunk_results_order_build, 'g' };

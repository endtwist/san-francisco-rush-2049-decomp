/*
 * crash_wreck_timer — advances the wreck state of one car each tick.
 *
 * Called for every car the car update processes; index is the car slot (s16). With rec = the car's CarData record and car
 * the car's Car, the state byte rec->clear works as follows. State 0: once the crash byte car->enabled is set and
 * rec->pl_excluded is not positive, it sets rec->respawn_event = -1 (the race frame update starts the explosion from that),
 * calls the camera helper 0x800C4F68(2, car, 0), moves to state 1 and stamps rec->wreck_time with the car clock. State 1:
 * after the car clock has advanced by more than 2.25 s in game mode 6 (battle), or 3.5 s otherwise, it moves to state 2,
 * which the car update acts on (respawn). Other states do nothing.
 *
 * dc-vary: 80152B70=00000000,8014A890=01000000; 80152B70=01000000,8014A110=00000000,80152924=00000000,8014A964=40600000; 80152B70=01000000,8014A110=00000006,80152924=00000000,8014A964=40100000
 *   (forced variants for car 0: state 0 with the crash byte set and pl_excluded 0; state 1 with the clock exactly 3.5 s, and in battle 2.25 s, after the stamp)
 *
 * ROM: 0x800D138C (360 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#include "crash/crash.h"

void crash_wreck_timer(s32 index_w)
{
    s32 i = (s16)index_w;
    CarData *rec;
    Car *car;

    NAT_IDX(i, 6);
    rec = &game_car[i];
    car = &cars[i];
    if (rec->clear == 0) {
        if (rec->pl_excluded > 0)
            return;
        if (car->enabled == 0)
            return;
        rec->respawn_event = -1;
        car_place_on_path(2, nat_map_n64(car), 0);
        rec->clear = 1;
        rec->wreck_time = car->clock;
    } else if (rec->clear == 1) {
        f32 limit = game_mode == 6 ? 2.25f : 3.5f;
        f32 dt = car->clock - rec->wreck_time;
        if (limit < dt)
            rec->clear = 2;
    }
}

PPRet pp_thunk_crash_wreck_timer(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    crash_wreck_timer((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_crash_wreck_timer = { "crash_wreck_timer", 0x800D138Cu, "i", 'v', 32, pp_thunk_crash_wreck_timer, 'h' };

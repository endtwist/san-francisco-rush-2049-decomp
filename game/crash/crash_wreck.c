/*
 * crash_wreck_timer — advances the wreck state of one car each tick.
 *
 * Called for every car the car update processes; index is the car slot (s16). With
 * rec = player record 0x80152818 + index * 0x3B8 and car = 0x8014A250 + index * 0x808,
 * the state byte rec+0x358 works as follows. State 0: once the crash byte car+0x640 is
 * set and rec+0x359 is not positive, it sets rec+0xED = -1 (the race frame update starts
 * the explosion from that), calls the camera helper 0x800C4F68(2, car, 0), moves to
 * state 1 and stamps rec+0x10C with the car clock car+0x714. State 1: after the car
 * clock has advanced by more than 2.25 s in game mode 6 (battle), or 3.5 s otherwise, it
 * moves to state 2, which the car update acts on (respawn). Other states do nothing.
 *
 * ROM: 0x800D138C (360 bytes)
 */
#include "crash/crash.h"

#define G_MODE  0x8014A110u
#define G_PREC  0x80152818u
#define G_CARS  0x8014A250u

void crash_wreck_timer(s32 index_w)
{
    s32 i = (s16)index_w;
    u32 rec = G_PREC + (u32)i * 0x3B8u;
    s8 st = pp_ld_s8(rec + 0x358);
    if (st == 0) {
        if (pp_ld_s8(rec + 0x359) > 0) return;
        u32 car = G_CARS + (u32)i * 0x808u;
        if (pp_ld_s8(car + 0x640) == 0) return;
        pp_st_s8(rec + 0xED, -1);
        pp_call_v(0x800C4F68u, "iii", "car_place_on_path", 3, pp_ai(2), pp_ai(car), pp_ai(0));
        pp_st_s8(rec + 0x358, 1);
        pp_st_f32(rec + 0x10C, pp_ld_f32(car + 0x714));
    } else if (st == 1) {
        u32 car = G_CARS + (u32)i * 0x808u;
        f32 limit = pp_ld_s32(G_MODE) == 6 ? 2.25f : 3.5f;
        f32 dt = pp_ld_f32(car + 0x714) - pp_ld_f32(rec + 0x10C);
        if (limit < dt) pp_st_s8(rec + 0x358, 2);
    }
}

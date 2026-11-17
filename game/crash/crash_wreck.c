/* game/crash/crash_wreck.c — hand decompilation of the wreck timer 0x800D138C
 * (ROM 0x800D138C..0x800D14F3, 360 bytes; the decomp label "car_select_handler" is
 * wrong), docs/078.
 *
 *   void crash_wreck_timer(s32 index)      index: s16 in a0 (sll/sra 16)
 *
 * Called once per tick by the car update 0x800E56F8 (0x800E5878) for every car it
 * updates. rec = 0x80152818 + index * 0x3B8 (player record), car = 0x8014A250 +
 * index * 0x808. Wreck state s8 rec+0x358:
 *   0: if s8 rec+0x359 <= 0 and the crash byte s8 car+0x640 != 0 (set by the crash
 *      detection 0x800E0B20, the car-vs-car contact 0x800CE358, the face contact
 *      0x800C5644 or the wheel force 0x800C6AA0): rec+0xED = -1 (the race frame
 *      update 0x800FA9B4 starts the explosion through 0x800AF06C next game frame),
 *      0x800C4F68(2, car, 0) (camera), rec+0x358 = 1, f32 rec+0x10C = car+0x714
 *      (the car's clock);
 *   1: when car+0x714 - rec+0x10C > 2.25 (game mode s32 0x8014A110 == 6, battle) or
 *      > 3.5 (other modes): rec+0x358 = 2 (the car update then calls 0x800D5828 and
 *      the respawn 0x800E543C(2, index));
 *   2, 3 and anything else: nothing.
 * 2.25 / 3.5 are lui immediates (0x4010 / 0x4060). The ROM spills a0 into its
 * caller's home slot (entry sp+0) and v0/a1 into its own frame around the call;
 * not mirrored (docs/067 sec. 2: caller frames are compared from sp+16). */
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

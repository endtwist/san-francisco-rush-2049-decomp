/* gamecore/race/replay.c — hand decompilation of the replay stream reader /
 * recorder func_800E5D64 (ROM 0x800E5D64..0x800E6273, 1296 bytes), docs/066.
 *
 *   s32 race_replay_step(s32 player, u32 dt_out)
 *
 * Called by the sim step 0x800E6AF8 for every local player in game mode 2
 * (docs/064 sec. 1). It always writes the tick length to *dt_out first.
 * Returns 0 normally, -1 = skip this player this tick, 1 = step the car a
 * second time this tick (the stream was recorded at a different rate).
 *
 * Data (all in the RDRAM mirror at the ROM's addresses; nothing compiled in):
 *   s8  0x80114738          playback disabled when nonzero
 *   u32 0x80152698[player]  replay slot -> slot+0 owner -> owner+0x28 ->
 *                           [0] stream record S:
 *     S+0x05 s8   mode: 0 off, > 0 playback, < 0 record
 *     S+0x34 f32  tick length the stream was recorded at
 *     S+0x4C u32  data base; three planes of `count` bytes:
 *                 [pos]            bits 0-2 gear+1, bit 3 car+0x732, bit 4 car+0x731
 *                 [pos+count]      s8 steer * 127
 *                 [pos+2*count]    gas*15 << 4 | brake*15
 *     S+0x50 u32  pos      S+0x54 u32 count
 *   f32 0x8002AFB8          tick length (1/60)
 *   f32 0x80124490          0.02 (50 Hz stream: skip every 6th tick, -1)
 *   f32 0x80124494          1/30 (30 Hz stream: step twice every 5th tick, 1)
 *   s32 0x80143FF4          sim ticks
 *   car 0x8014A250 + player*0x808: +0x720 steer, +0x728 brake, +0x72C gas,
 *       +0x730 s8 gear, +0x731/+0x732 s8 flags (0x732 = reset request)
 *   rec 0x80152818 + player*0x3B8: +0xEF s8 locked (finished) — no recording
 * The float literals 127, 15, 0.5 are immediates of the ROM code (lui). */
#include "ported/rt/pp_rt.h"
#include "race/race.h"

#define G_TICK_LEN   0x8002AFB8u
#define G_NO_PLAY    0x80114738u
#define G_SLOTS      0x80152698u
#define G_RATE_50    0x80124490u
#define G_RATE_30    0x80124494u
#define G_TICKS      0x80143FF4u
#define G_CARS       0x8014A250u
#define G_PREC       0x80152818u

/* |ticks| mod m == 2 (the ROM: negu, div, mfhi; |INT_MIN| stays INT_MIN) */
static int tick_phase2(s32 m)
{
    s32 t = pp_ld_s32(G_TICKS);
    s32 a = t < 0 ? (s32)(0u - (u32)t) : t;
    return pp_rem_s32(a, m) == 2;
}

s32 race_replay_step(s32 player, u32 dt_out)
{
    pp_st_f32(dt_out, pp_ld_f32(G_TICK_LEN));
    if (pp_ld_s8(G_NO_PLAY) != 0) return 0;
    u32 slot = pp_ld_u32(G_SLOTS + (u32)player * 4u);
    if (slot == 0) return 0;
    u32 s = pp_ld_u32(pp_ld_u32(pp_ld_u32(slot) + 0x28));
    s32 mode = pp_ld_s8(s + 5);
    if (mode == 0) return 0;
    u32 car = G_CARS + (u32)player * 0x808u;

    if (mode > 0) {                                   /* playback */
        pp_st_f32(dt_out, pp_ld_f32(s + 0x34));
        f32 rate = pp_ld_f32(s + 0x34);
        if (pp_ld_f32(G_TICK_LEN) != rate && pp_ld_f32(G_RATE_50) == rate && tick_phase2(6)) return -1;
        u32 pos = pp_ld_u32(s + 0x50);
        if (pp_ld_u32(s + 0x54) == pos) {             /* end of stream: neutral controls */
            pp_st_s8(car + 0x732, 0);
            pp_st_s8(car + 0x731, 0);
            pp_st_f32(car + 0x720, 0.0f);
            pp_st_f32(car + 0x72C, 0.0f);
            pp_st_f32(car + 0x728, 0.0f);
        } else {
            u32 base = pp_ld_u32(s + 0x4C);
            pp_st_s8(car + 0x730, (s8)((pp_ld_u8(base + pos) & 7) - 1));
            pp_st_s8(car + 0x732, (s8)((pp_ld_u8(pp_ld_u32(s + 0x4C) + pp_ld_u32(s + 0x50)) & 8) >> 3));
            pp_st_s8(car + 0x731, (s8)((pp_ld_u8(pp_ld_u32(s + 0x4C) + pp_ld_u32(s + 0x50)) & 0x10) >> 4));
            u32 n = pp_ld_u32(s + 0x54);
            pp_st_f32(car + 0x720, (f32)pp_ld_s8(pp_ld_u32(s + 0x4C) + pp_ld_u32(s + 0x50) + n) / 127.0f);
            n = pp_ld_u32(s + 0x54);
            pp_st_f32(car + 0x72C, (f32)(pp_ld_u8(pp_ld_u32(s + 0x4C) + pp_ld_u32(s + 0x50) + n + n) >> 4) / 15.0f);
            n = pp_ld_u32(s + 0x54);
            pp_st_f32(car + 0x728, (f32)(pp_ld_u8(pp_ld_u32(s + 0x4C) + pp_ld_u32(s + 0x50) + n + n) & 15) / 15.0f);
            pp_st_u32(s + 0x50, pp_ld_u32(s + 0x50) + 1);
        }
        rate = pp_ld_f32(s + 0x34);
        if (pp_ld_f32(G_TICK_LEN) != rate && pp_ld_f32(G_RATE_30) == rate && tick_phase2(5)) return 1;
        return 0;
    }

    /* record (mode < 0): not once the car has finished, not past the end */
    if (pp_ld_s8(G_PREC + (u32)player * 0x3B8u + 0xEF) != 0) return 0;
    u32 pos = pp_ld_u32(s + 0x50);
    if (!(pos < pp_ld_u32(s + 0x54))) return 0;
    pp_st_u8(pp_ld_u32(s + 0x4C) + pos,
             (u8)(((u32)pp_ld_s8(car + 0x731) << 4) | (u32)(pp_ld_s8(car + 0x730) + 1) | ((u32)pp_ld_s8(car + 0x732) << 3)));
    f32 st = pp_ld_f32(car + 0x720) * 127.0f;
    f32 r = st < 0.0f ? pp_ld_f32(car + 0x720) * 127.0f - 0.5f : pp_ld_f32(car + 0x720) * 127.0f + 0.5f;
    u32 n = pp_ld_u32(s + 0x54);
    pp_st_u8(pp_ld_u32(s + 0x4C) + pp_ld_u32(s + 0x50) + n, (u8)pp_f2i_s32(r));
    n = pp_ld_u32(s + 0x54);
    u32 brake = pp_f2i_u32(pp_ld_f32(car + 0x728) * 15.0f + 0.5f) & 0xFFu;
    u32 gas = pp_f2i_u32(pp_ld_f32(car + 0x72C) * 15.0f + 0.5f);
    pp_st_u8(pp_ld_u32(s + 0x4C) + pp_ld_u32(s + 0x50) + n + n, (u8)(brake | (gas << 4)));
    pp_st_u32(s + 0x50, pp_ld_u32(s + 0x50) + 1);
    return 0;
}

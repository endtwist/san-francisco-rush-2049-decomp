/*
 * race_replay_step — replay stream reader and recorder, one player per call.
 *
 * Called by the sim step for each local player in game mode 2. It writes the tick
 * length to *dt_out first. It returns 0 normally, -1 to skip this player this tick,
 * or 1 to step the car a second time this tick (the stream was recorded at a
 * different rate). The stream record comes from the replay slot table (0x80152698):
 * its mode (negative records, positive plays back), tick length, and three byte
 * planes of gear and flags, steer, and gas and brake. A 50 Hz stream skips every
 * sixth tick; a 30 Hz stream steps twice every fifth. A finished (locked) car is
 * not recorded.
 *
 * ROM: 0x800E5D64 (1296 bytes)
 */
#include "runtime/pp_rt.h"
#include "race/race.h"
#include "state.h"
#include "records.h"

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
    s32 t = LD(g_framecount);
    s32 a = t < 0 ? (s32)(0u - (u32)t) : t;
    return pp_rem_s32(a, m) == 2;
}

s32 race_replay_step(s32 player, u32 dt_out)
{
    pp_st_f32(dt_out, LD(g_tick_len));
    if (LD(disable_flag) != 0) return 0;
    u32 slot = LD(slot_table, player, slot);
    if (slot == 0) return 0;
    u32 s = pp_ld_u32(pp_ld_u32(pp_ld_u32(slot) + 0x28));
    s32 mode = pp_ld_s8(s + 5);
    if (mode == 0) return 0;
    u32 car = G_CARS + (u32)player * 0x808u;

    if (mode > 0) {                                   /* playback */
        pp_st_f32(dt_out, pp_ld_f32(s + 0x34));
        f32 rate = pp_ld_f32(s + 0x34);
        if (LD(g_tick_len) != rate && LD(dt_pal_addr) == rate && tick_phase2(6)) return -1;
        u32 pos = LDR(hud_7544, s, pos);
        if (LDR(hud_7544, s, len) == pos) {             /* end of stream: neutral controls */
            pp_st_s8(car + 0x732, 0);
            pp_st_s8(car + 0x731, 0);
            pp_st_f32(car + 0x720, 0.0f);
            pp_st_f32(car + 0x72C, 0.0f);
            pp_st_f32(car + 0x728, 0.0f);
        } else {
            u32 base = LDR(hud_7544, s, pos_buf);
            pp_st_s8(car + 0x730, (s8)((pp_ld_u8(base + pos) & 7) - 1));
            pp_st_s8(car + 0x732, (s8)((pp_ld_u8(LDR(hud_7544, s, pos_buf) + LDR(hud_7544, s, pos)) & 8) >> 3));
            pp_st_s8(car + 0x731, (s8)((pp_ld_u8(LDR(hud_7544, s, pos_buf) + LDR(hud_7544, s, pos)) & 0x10) >> 4));
            u32 n = LDR(hud_7544, s, len);
            pp_st_f32(car + 0x720, (f32)pp_ld_s8(LDR(hud_7544, s, pos_buf) + LDR(hud_7544, s, pos) + n) / 127.0f);
            n = LDR(hud_7544, s, len);
            pp_st_f32(car + 0x72C, (f32)(pp_ld_u8(LDR(hud_7544, s, pos_buf) + LDR(hud_7544, s, pos) + n + n) >> 4) / 15.0f);
            n = LDR(hud_7544, s, len);
            pp_st_f32(car + 0x728, (f32)(pp_ld_u8(LDR(hud_7544, s, pos_buf) + LDR(hud_7544, s, pos) + n + n) & 15) / 15.0f);
            STR(hud_7544, s, pos, LDR(hud_7544, s, pos) + 1);
        }
        rate = pp_ld_f32(s + 0x34);
        if (LD(g_tick_len) != rate && LD(dt_ntsc_addr) == rate && tick_phase2(5)) return 1;
        return 0;
    }

    /* record (mode < 0): not once the car has finished, not past the end */
    if (LD(game_car, player, place_locked) != 0) return 0;
    u32 pos = LDR(hud_7544, s, pos);
    if (!(pos < LDR(hud_7544, s, len))) return 0;
    pp_st_u8(LDR(hud_7544, s, pos_buf) + pos,
             (u8)(((u32)pp_ld_s8(car + 0x731) << 4) | (u32)(pp_ld_s8(car + 0x730) + 1) | ((u32)pp_ld_s8(car + 0x732) << 3)));
    f32 st = pp_ld_f32(car + 0x720) * 127.0f;
    f32 r = st < 0.0f ? pp_ld_f32(car + 0x720) * 127.0f - 0.5f : pp_ld_f32(car + 0x720) * 127.0f + 0.5f;
    u32 n = LDR(hud_7544, s, len);
    pp_st_u8(LDR(hud_7544, s, pos_buf) + LDR(hud_7544, s, pos) + n, (u8)pp_f2i_s32(r));
    n = LDR(hud_7544, s, len);
    u32 brake = pp_f2i_u32(pp_ld_f32(car + 0x728) * 15.0f + 0.5f) & 0xFFu;
    u32 gas = pp_f2i_u32(pp_ld_f32(car + 0x72C) * 15.0f + 0.5f);
    pp_st_u8(LDR(hud_7544, s, pos_buf) + LDR(hud_7544, s, pos) + n + n, (u8)(brake | (gas << 4)));
    STR(hud_7544, s, pos, LDR(hud_7544, s, pos) + 1);
    return 0;
}

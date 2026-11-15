/* gamecore/race/sim_step.c — hand decompilation of the per-tick simulation
 * step func_800E6AF8 (ROM 0x800E6AF8..0x800E702F, 1336 bytes), docs/064.
 *
 * Runs on the gamecore RDRAM mirror (gamecore/ported/rt/pp_rt.h accessors);
 * every callee goes through pp_call, so in the validation build the callee is
 * the ROM code in mipsi (isolation) and in production the C port registered
 * for its address (or a LOUD stub). No ROM-derived constant is compiled in:
 * the tick length is read from the mirror (0x8002AFB8), as the ROM does.
 * The two literals below that are not addresses are immediates of the ROM
 * code itself (10.0f = lui 0x4120, the 6-record loop bound, the 0x808 /
 * 0x3B8 / 0x4C strides, the mode numbers 2/4/6).
 *
 * Structure (from the ROM disassembly):
 *   gate:    game state 0x801174B4 & 0x00600008 (pre-GO 0x200000, in-race
 *            0x400000, attract 0x8) and the run flag u16 0x801525F0.
 *   clock:   ticks 0x80143FF4 += 1; race clock 0x801543CC = ticks * tick_len.
 *   speed:   for each of the 6 player records (0x80152818 + i*0x3B8) whose
 *            +0x380 is 0 and whose car (0x8014A250 + i*0x808) has +0x7CA == 0:
 *            car+0x3F0 = |car velocity +0x788..+0x790|.
 *   input:   0x800E681C (car controls for every local player).
 *   players: for each local player p < s16 0x80153FD2 (player struct
 *            0x8014A118 + p*0x4C, byte +0 = car index):
 *              timebase: mode 0x8014A110 == 2 (time-sliced / link mode):
 *                        n = 0x800E5D64(p, &dt); n < 0 skips the player;
 *                        +0x710 += 1, +0x718 = dt, +0x714 = +0x710 * dt;
 *                        and the car is stepped a second time when n > 0.
 *                        other modes: +0x718 = (ticks - +0x710) * tick_len,
 *                        +0x710 = ticks, +0x714 = race clock.
 *              0x800E5C9C(car)                (auto clutch)
 *              start-of-reset: if car+0x732 && (mode != 6 || car+0x640) &&
 *                game state has 0x400000 && car+0x6C4 == -1 && rec+0xEF == 0
 *                && rec+0x359 == 0 && 0x8013FECB == 0 && (0x80142760 == 0
 *                || (speed < 10 && rec+0x358 == 0)):
 *                  mode 4 -> 0x800C3578(p); car+0x6CC = 1;
 *                  0x800C54F0(car index, 0)
 *              rec+0x359 < 2 -> 0x800E56F8 (car update; IPA: car index in s4)
 *              else          -> 0x800CED3C(car)
 *   AI:      round-robin AI schedule: s16 column 0x80153F24 += 1 within row
 *            s16 0x80153E84 of the s16[3] table 0x80120E74; entry -1 wraps
 *            to column 0 and row = s16 0x80153F08. The entry is how many AI
 *            cars step this tick: each takes the next index from the list
 *            s16 0x80152808[] at cursor s16 0x80153F40 (wraps at s16
 *            0x8015274C), gets the non-mode-2 timebase and 0x800E56F8 with
 *            its car+0x7C6 as the IPA slot.
 *   tail:    cursor == 0 -> 0x800D5050 (players_race_update); 0x800DEC8C.
 */
#include "ported/rt/pp_rt.h"
#include "race/race.h"

/* globals (N64 addresses) */
#define G_STATE        0x801174B4u   /* u32 game state flags */
#define G_RUN          0x801525F0u   /* u16 sim run flag */
#define G_TICKS        0x80143FF4u   /* s32 ticks */
#define G_TICK_LEN     0x8002AFB8u   /* f32 tick length (data, read from the mirror) */
#define G_CLOCK        0x801543CCu   /* f32 race clock */
#define G_PREC         0x80152818u   /* player/car records, stride 0x3B8 */
#define G_CARS         0x8014A250u   /* car structs, stride 0x808 */
#define G_NPLAYERS     0x80153FD2u   /* s16 local players */
#define G_PLAYERS      0x8014A118u   /* player structs, stride 0x4C, +0 car index */
#define G_MODE         0x8014A110u   /* s32 game mode */
#define G_NOSTART      0x8013FECBu   /* s8 */
#define G_RESET_SPEED  0x80142760u   /* s8: reset needs speed < 10 */
#define G_SCHED_COL    0x80153F24u   /* s16 */
#define G_SCHED_ROW    0x80153E84u   /* s16 */
#define G_SCHED_ROW0   0x80153F08u   /* s16 row after wrap */
#define G_SCHED_TAB    0x80120E74u   /* s16[rows][3] */
#define G_AI_CURSOR    0x80153F40u   /* s16 */
#define G_AI_LIST      0x80152808u   /* s16[] AI car indices */
#define G_AI_COUNT     0x8015274Cu   /* s16 */

#define REC_STRIDE  0x3B8u
#define CAR_STRIDE  0x808u
#define PL_STRIDE   0x4Cu

static void car_update(s32 slot)      /* 0x800E56F8: IPA, slot in s4 */
{
    pp_call_v(0x800E56F8u, "i", "func_800E56F8", 1, pp_ai((u32)slot));
}

/* non-mode-2 timebase: dt from the tick difference, then catch up */
static void car_timebase(u32 car, f32 tick_len)
{
    s32 d = pp_ld_s32(G_TICKS) - pp_ld_s32(car + 0x710);
    pp_st_f32(car + 0x718, (f32)d * tick_len);
    pp_st_s32(car + 0x710, pp_ld_s32(G_TICKS));
    pp_st_f32(car + 0x714, pp_ld_f32(G_CLOCK));
}

void race_sim_step(void)
{
    if (!(pp_ld_u32(G_STATE) & 0x00600008u)) return;
    if (pp_ld_u16(G_RUN) == 0) return;

    PP_FRAME(fp, 0x10);                 /* frame */ /* sp+0x70: dt out of 0x800E5D64 */
    const u32 dt_addr = fp;

    /* clock */
    s32 t = pp_ld_s32(G_TICKS) + 1;
    pp_st_s32(G_TICKS, t);
    f32 tick_len = pp_ld_f32(G_TICK_LEN);
    pp_st_f32(G_CLOCK, (f32)t * tick_len);

    /* speed magnitude */
    for (u32 i = 0; i < 6; i++) {
        if (pp_ld_u32(G_PREC + i * REC_STRIDE + 0x380) != 0) continue;
        u32 car = G_CARS + i * CAR_STRIDE;
        if (pp_ld_s16(car + 0x7CA) != 0) continue;
        f32 x = pp_ld_f32(car + 0x788), y = pp_ld_f32(car + 0x78C), z = pp_ld_f32(car + 0x790);
        f32 xy = x * x + y * y;
        f32 zz = z * z;
        pp_st_f32(car + 0x3F0, sqrtf(zz + xy));
    }

    pp_call_v(0x800E681Cu, "", "func_800E681C", 0);   /* car controls */

    /* local players. n mirrors the ROM's stack word sp+0x74: written only in
     * mode 2, read by the "step again" test in every mode, kept across players
     * (its value on entry is stack garbage in the ROM; 0 here). */
    s32 n = 0;
    for (s32 p = 0; p < pp_ld_s16(G_NPLAYERS); p++) {
        u32 pl = G_PLAYERS + (u32)p * PL_STRIDE;
        u32 car = G_CARS + (u32)pp_ld_u8(pl) * CAR_STRIDE;
        s32 again = 0;
        for (;;) {
            s32 mode = pp_ld_s32(G_MODE);
            if (mode == 2) {
                n = (s32)pp_call_i(0x800E5D64u, "ii", "func_800E5D64", 2, pp_ai((u32)p), pp_ai(dt_addr));
                if (n < 0) break;
                s32 f = pp_ld_s32(car + 0x710) + 1;
                pp_st_s32(car + 0x710, f);
                pp_st_f32(car + 0x718, pp_ld_f32(dt_addr));
                pp_st_f32(car + 0x714, (f32)f * pp_ld_f32(dt_addr));
            } else {
                car_timebase(car, tick_len);
            }
            pp_call_v(0x800E5C9Cu, "i", "func_800E5C9C", 1, pp_ai(car));   /* auto clutch */

            if (pp_ld_s8(car + 0x732) != 0) {
                mode = pp_ld_s32(G_MODE);
                if ((mode != 6 || pp_ld_s8(car + 0x640) != 0)
                    && (pp_ld_u32(G_STATE) & 0x00400000u)
                    && pp_ld_s16(car + 0x6C4) == -1) {
                    u32 rec = G_PREC + (u32)pp_ld_u8(pl) * REC_STRIDE;
                    if (pp_ld_s8(rec + 0xEF) == 0 && pp_ld_s8(rec + 0x359) == 0 && pp_ld_s8(G_NOSTART) == 0) {
                        int go = 1;
                        if (pp_ld_s8(G_RESET_SPEED) != 0)
                            go = pp_ld_f32(car + 0x3F0) < 10.0f && pp_ld_s8(rec + 0x358) == 0;
                        if (go) {
                            if (mode == 4) pp_call_v(0x800C3578u, "i", "func_800C3578", 1, pp_ai((u32)p));
                            pp_st_s8(car + 0x6CC, 1);
                            pp_call_v(0x800C54F0u, "ii", "func_800C54F0", 2, pp_ai(pp_ld_u8(pl)), pp_ai(0));
                        }
                    }
                }
            }

            u32 ci = pp_ld_u8(pl);
            if (pp_ld_s8(G_PREC + ci * REC_STRIDE + 0x359) < 2) car_update((s32)ci);
            else pp_call_v(0x800CED3Cu, "i", "menu_audio_settings", 1, pp_ai(car));

            if (pp_ld_s32(G_MODE) == 2 && !again && n > 0) { again = 1; continue; }
            break;
        }
    }

    /* AI schedule */
    s16 col = (s16)(pp_ld_s16(G_SCHED_COL) + 1);
    pp_st_s16(G_SCHED_COL, col);
    u32 row = G_SCHED_TAB + (u32)(pp_ld_s16(G_SCHED_ROW) * 6);
    if (pp_ld_s16(row + (u32)(col * 2)) == -1) {
        pp_st_s16(G_SCHED_COL, 0);
        pp_st_s16(G_SCHED_ROW, pp_ld_s16(G_SCHED_ROW0));
        row = G_SCHED_TAB + (u32)(pp_ld_s16(G_SCHED_ROW) * 6);
    }
    s16 nai = pp_ld_s16(row + (u32)(pp_ld_s16(G_SCHED_COL) * 2));
    if (nai > 0) {
        for (s16 k = 0; k < nai; k = (s16)(k + 1)) {
            s16 cur = pp_ld_s16(G_AI_CURSOR);
            u32 car = G_CARS + (u32)pp_ld_s16(G_AI_LIST + (u32)(cur * 2)) * CAR_STRIDE;
            car_timebase(car, tick_len);
            car_update(pp_ld_s16(car + 0x7C6));
            pp_st_s16(G_AI_CURSOR, (s16)(pp_ld_s16(G_AI_CURSOR) + 1));
            if (!(pp_ld_s16(G_AI_CURSOR) < pp_ld_s16(G_AI_COUNT))) pp_st_s16(G_AI_CURSOR, 0);
        }
    }
    if (pp_ld_s16(G_AI_CURSOR) == 0) pp_call_v(0x800D5050u, "", "players_race_update", 0);
    pp_call_v(0x800DEC8Cu, "", "main_menu_render", 0);
}

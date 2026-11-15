/* ============================================================================
 * gamecore/race/race.c — decompiled race logic (doc 043).
 *
 * Source: hand decompilation (T1) of MIPS read from the resident main segment
 * (/tmp/m64ctl/rdram_race2_true.bin; disassembled with tools/race/mdis.py).
 * Every function operates on the RDRAM mirror at the ROM's own addresses.
 * FPU: single precision throughout, separate mul/add rounding (build with
 * -ffp-contract=off), float->int via C cast (= MIPS trunc.w.s).
 *
 * Validation (tools/race + gamecore/race/test_race.c + test/oracle_race.c,
 * doc 043). "replay" = emulator frame-pair replay; "oracle" = the same
 * function run as ROM code (mipsi interpreter) and as C on synthetic states,
 * memory + external-call log compared:
 *   race_rank_update        0x800D1AB0  replay: exact places every frame of 8
 *                                       emulator races; oracle: 4,000 states
 *                                       (ties, permuted slots, locked/out cars)
 *   race_check_checkpoints  0x800F8EC8  per-frame replay: checkpoint/lap/side/
 *   race_passed_checkpoint  0x800D24C8  odometer/prev-pos/prev-dot fields match;
 *                                       oracle: 6,432 states incl. the in-race
 *                                       arming write (never runs in any capture:
 *                                       all captured tracks arm at race start)
 *   race_finish_place       0x800D1CE0  locked places + finish times match at
 *                                       all 5 AI finishes in the trace
 *   race_distance_update    0x800ECC18  per-frame REC_DIST/node fields match
 *   race_road_length        0x800BA00C    (validated through REC_DIST)
 *   race_road_next          0x800B9F60    (validated through REC_DIST)
 *   race_car_tracked        0x800CF604    (validated through REC_DIST)
 *   race_vec_normalize      0x80098A54    (validated through REC_DIST)
 *   race_car_snapshot       0x800D4D84  car+0x734..0x757 match every frame (6 cars)
 *   race_record_init        0x800EC270  init-owned fields match at 7 race starts
 *   race_clock_tick         (0x800E6AF8 fragment) race clock matches every frame
 *   race_lap_time_record    0x800D2054  oracle only (human-only path; no emulator capture)
 *   race_split_time         0x800D2458  oracle only (local-player path; no emulator capture)
 * ==========================================================================*/
#include "race.h"
#include "ported/rt/pp_rt.h"
#include <math.h>
#include <stdio.h>

RaceHooks race_hooks;

/* ---- hook trampolines (loud stubs when unset) --------------------------- */
static void call_sfx(s32 id, s32 slot, s32 a2, s32 a3)
{
    if (race_hooks.sfx_play) { race_hooks.sfx_play(id, slot, a2, a3); return; }
    GC_STUB("0x80092360 sfx_play not wired (audio subsystem)");
}
static void call_hud_message(s32 a0, f32 a1, s32 a2, s32 a3, s32 s10, s32 s14, s32 s18)
{
    if (race_hooks.hud_message) { race_hooks.hud_message(a0, a1, a2, a3, s10, s14, s18); return; }
    GC_STUB("0x800D197C hud_message not wired (hud subsystem)");
}
static void call_format_time(f32 t, u32 dst, s32 mode)
{
    if (race_hooks.format_time) { race_hooks.format_time(t, dst, mode); return; }
    GC_STUB("0x800D2128 split time formatter not decompiled (hud subsystem)");
}
static void call_distance_update(void)
{
    if (race_hooks.distance_update) { race_hooks.distance_update(); return; }
    race_distance_update();
}
static void call_branch_remap(s32 b, s32 n, s32* ob, s32* on)
{
    if (race_hooks.branch_remap) { race_hooks.branch_remap(b, n, ob, on); return; }
    /* No hook: the ROM call itself (0x800ED2D4..0x800ED2EC in 0x800ECC18):
     * a0 = branch, a1 = node, a2 = &branch (sp+0xC4), a3 = &node (sp+0xC0),
     * fifth argument (sp+0x10) = 0; v0 is not used. Both out words live in
     * 0x800ECC18's 0xF0-byte frame, modelled at the ROM's sp (PP_FRAME_ROM),
     * so the callee (0x800D3430: race_branch_remap in branch.c in production,
     * the ROM code under the oracle) runs at the ROM's own stack pointer. */
    if (!pp_sp) pp_rt_init();
    PP_FRAME_ROM(fp, 0xF0);
    pp_st_s32(fp + 0xC4, b);
    pp_st_s32(fp + 0xC0, n);
    pp_st_s32(fp + 0x10, 0);
    pp_call_v(0x800D3430u, "iiiii", "race_branch_remap", 5, pp_ai((u32)b), pp_ai((u32)n), pp_ai(fp + 0xC4u),
              pp_ai(fp + 0xC0u), pp_ai(0));
    *ob = pp_ld_s32(fp + 0xC4);
    *on = pp_ld_s32(fp + 0xC0);
}
static f32 call_music_get(void)
{
    if (race_hooks.music_get) return race_hooks.music_get();
    /* no hook: the ROM call (jal 0x80001578, result in f0), dispatched like
     * every other callee (production: whatever 0x80001578 resolves to) */
    return pp_call_f(0x80001578u, "", "music_get", 0);
}
static void call_music_set(f32 v)
{
    if (race_hooks.music_set) { race_hooks.music_set(v); return; }
    pp_call_v(0x8000153Cu, "f", "music_set", 1, pp_af(v));   /* the ROM call, f12 = v */
}

/* ---- 0x8008B3C8: vec3 magnitude ------------------------------------------
 * lwc1 x,y,z; f4=x*x; f6=y*y; f8=f4+f6; f10=z*z; f0=f10+f8; sqrt.s */
f32 race_vec_mag(const f32 v[3])
{
    f32 xy = v[0] * v[0] + v[1] * v[1];
    f32 s = v[2] * v[2] + xy;
    return sqrtf(s);
}

/* ---- 0x800D1AB0 race_rank_update (448 B) ---------------------------------
 * Places every car that is still racing by its race distance (REC_DIST,
 * truncated to int), behind the cars whose place is already locked. Cars
 * marked REC_OUT>0 that have not finished are skipped and also do not take
 * a place in this pass. Selection sort, descending distance; ties keep the
 * earlier list entry (strict `<`, ROM `slt` at 0x800D1C40 — this is what
 * decides ties).
 *
 * Both arrays are locals of the ROM's 0x48-byte frame and are modelled there
 * (PP_FRAME_ROM on the shadow stack, docs/071 sec. 3), not as host arrays:
 *   list s16 [cnt] at sp+0x30, indexed by the running count;
 *   dist s32 [slot] at sp+0x18, indexed by the car's SLOT (car+0x7C6), not
 *   by the list position. dist[6] / dist[7] therefore alias list[0..1] /
 *   list[2..3], and a count > 12 or a slot > 11 runs past the frame into the
 *   caller's frame — the ROM does exactly that, so the C does too (an earlier
 *   version used host arrays list[8] / dist[8]: memory-unsafe on such states,
 *   and blind to the aliasing; docs/071 sec. 1 demoted it).
 * The ROM swaps list entries with a triple XOR (0x800D1CA0..0x800D1CD4),
 * which zeroes list[i] when best == i; reproduced as written. The ROM also
 * uses s0 / s1 without saving them (its callers are IPA-compiled around
 * that); host C has no callee-visible equivalent. */
void race_rank_update(void)
{
    if (!pp_sp) pp_rt_init();   /* hosts that never ran the pp runtime (test_race, oracle_race) */
    PP_FRAME_ROM(fp, 0x48);
    const u32 list = fp + 0x30, dist = fp + 0x18;
    s32 n = gc_rs8(RACE_G_NUM_CARS);
    s16 nskip = 0, cnt = 0;
    s16 i, j;

    for (i = 0; i < n; i++) {
        u32 car = race_car(i);
        s16 slot = gc_rs16(car + CAR_SLOT);
        u32 rec = race_rec(slot);
        if (gc_rs8(rec + REC_OUT) > 0 &&
            gc_rs8(car + CAR_LAPS) < gc_rs16(RACE_G_TOTAL_LAPS)) {
            nskip++;
            continue;
        }
        if (gc_rs8(rec + REC_LOCKED) != 1) {
            pp_st_s16(list + (u32)cnt * 2u, slot);
            cnt++;
        }
    }
    if (cnt == 0) return;
    for (i = 0; i < cnt; i++) {
        s16 s = pp_ld_s16(list + (u32)i * 2u);
        pp_st_s32(dist + (u32)(s32)s * 4u, (s32)gc_rf32(race_rec(s) + REC_DIST));
    }
    for (i = 0; i < cnt; i++) {
        s16 best = i;
        for (j = (s16)(i + 1); j < cnt; j++)
            if (pp_ld_s32(dist + (u32)(s32)pp_ld_s16(list + (u32)best * 2u) * 4u) <
                pp_ld_s32(dist + (u32)(s32)pp_ld_s16(list + (u32)j * 2u) * 4u)) best = j;
        u32 pb = list + (u32)best * 2u, pi = list + (u32)i * 2u;
        gc_w8(race_rec(pp_ld_s16(pb)) + REC_PLACE, (u8)(i + n - cnt - nskip));
        pp_st_s16(pb, (s16)(pp_ld_s16(pb) ^ pp_ld_s16(pi)));
        pp_st_s16(pi, (s16)(pp_ld_s16(pi) ^ pp_ld_s16(pb)));
        pp_st_s16(pb, (s16)(pp_ld_s16(pb) ^ pp_ld_s16(pi)));
    }
}

/* ---- 0x800D1CE0 race_finish_place (884 B) --------------------------------
 * Called when `slot` crosses the line on its last lap with race time t.
 * Locks the slot, then re-sorts all locked slots by finish time (bubble
 * sort, ascending) and assigns places 0..k; finally re-ranks the rest.
 *
 * Both arrays are locals of the ROM's 0x88-byte frame, modelled there
 * (PP_FRAME_ROM, as race_rank_update): list s16 [k] at sp+0x70, times f32
 * [k] at sp+0x54. times[7] (sp+0x70) aliases list[0..1], and the music-fade
 * path saves k (s16) at sp+0x7E = list[7] and the loop index (0) at sp+0x86
 * around its two calls; with 8 locked records the ROM therefore sorts and
 * places with those clobbered entries, and with more it writes past its frame.
 * The C does the same (host arrays list[8]/times[8] were blind to the
 * aliasing and memory-unsafe past 8). */
void race_finish_place(s32 slot, f32 t)
{
    u32 rec0 = race_rec(slot);
    s32 n, total;
    s16 i, k = -1, fincount = 0;
    if (!pp_sp) pp_rt_init();   /* hosts that never ran the pp runtime (test_race, oracle_race) */
    PP_FRAME_ROM(fp, 0x88);
    const u32 list = fp + 0x70, times = fp + 0x54;
#define LIST(i) (list + (u32)(s32)(i) * 2u)
#define TIMES(i) (times + (u32)(s32)(i) * 4u)
    const f32 nine = 9.0f;
    const f32 base = gc_rf32(RACE_K_FINISH_BASE);   /* 5999.999f */

    gc_w8(rec0 + REC_LOCKED, 1);
    gc_wf32(rec0 + REC_FINTIME, t);
    n = gc_rs8(RACE_G_NUM_CARS);

    for (i = 0; i < n; i++) {
        s16 s = gc_rs16(race_car(i) + CAR_SLOT);
        u32 r = race_rec(s);
        u32 cc;
        if (gc_rs8(r + REC_LOCKED) != 1) continue;
        k++;
        pp_st_s16(LIST(k), s);
        cc = race_car(s);                         /* car indexed by slot */
        pp_st_f32(TIMES(k), gc_rf32(r + REC_FINTIME));
        if (gc_rs8(cc + CAR_KIND) == 2) {
            if (gc_rs32(RACE_G_GAME_MODE) != 2 || cc == race_car(0))
                fincount++;
        }
        total = gc_rs16(RACE_G_TOTAL_LAPS);
        if (gc_rs8(r + REC_OUT) > 0 && gc_rs8(cc + CAR_LAPS) < total) {
            f32 lap = gc_rf32(RACE_G_LAP_LENGTH);
            s32 q = (s32)(nine * lap);
            pp_st_f32(TIMES(k), (base + (f32)q) - gc_rf32(r + REC_DIST));
        }
    }

    if (gc_rs8(race_car(slot) + CAR_KIND) == 2) {
        if (fincount == gc_rs16(RACE_G_NUM_HUMANS) ||
            (gc_rs32(RACE_G_GAME_MODE) == 2 && fincount == 1)) {
            if (gc_rs8(RACE_G_MUSIC_DONE) == 0) {
                gc_w8(RACE_G_MUSIC_DONE, 1);
                pp_st_s16(fp + 0x86, 0);      /* sh t0 (loop index, 0 here), 0x86(sp) */
                pp_st_s16(fp + 0x7E, k);      /* sh t3 (k), 0x7E(sp) = list[7] */
                call_music_set(1.0f - call_music_get());
                k = pp_ld_s16(fp + 0x7E);     /* reloaded after the calls */
            }
        }
    }

    if (k > 0) {
        s16 a, b;
        for (a = 0; a < k; a++) {
            s16 m = (s16)(k - a);
            for (b = 0; b < m; b++) {
                f32 t1 = pp_ld_f32(TIMES(b + 1)), t0 = pp_ld_f32(TIMES(b));
                if (t1 < t0) {                /* ROM order: both lists loaded, then stored */
                    s16 l0 = pp_ld_s16(LIST(b)), l1 = pp_ld_s16(LIST(b + 1));
                    pp_st_f32(TIMES(b), t1); pp_st_f32(TIMES(b + 1), t0);
                    pp_st_s16(LIST(b + 1), l0); pp_st_s16(LIST(b), l1);
                }
            }
        }
    }
    for (i = 0; i < k + 1; i++) {
        s16 s = pp_ld_s16(LIST(i));
        u32 r = race_rec(s);
        if (gc_rs8(r + REC_OUT) > 0 &&
            gc_rs8(race_car(s) + CAR_LAPS) < gc_rs16(RACE_G_TOTAL_LAPS))
            gc_w8(r + REC_PLACE, (u8)(gc_rs16(RACE_G_NUM_PLAYERS) - k + i - 1));
        else
            gc_w8(r + REC_PLACE, (u8)i);
    }
    race_rank_update();
#undef LIST
#undef TIMES
}

/* ---- 0x800D2054 race_lap_time_record (212 B) -----------------------------
 * Human slots only: lap time = t minus the earlier laps; best lap kept. */
void race_lap_time_record(s32 slot, f32 t)
{
    u32 base, p;
    u8 idx;
    u32 j;
    if (gc_r32(RACE_G_DEBUG_FLAGS) & 8) return;
    if (gc_rs32(RACE_G_GAME_MODE) == 1) return;
    if (!(slot < gc_rs16(RACE_G_NUM_HUMANS))) return;
    idx = gc_r8(RACE_G_LAP_INDEX + (u32)slot);
    base = RACE_G_LAP_TIMES + (u32)slot * 32u;
    p = base + (u32)idx * 4u;
    gc_wf32(p, t);
    for (j = 0; j < idx; j++)
        gc_wf32(p, gc_rf32(p) - gc_rf32(base + j * 4u));
    if (gc_rf32(p) < gc_rf32(RACE_G_BEST_LAP + (u32)slot * 4u))
        gc_wf32(RACE_G_BEST_LAP + (u32)slot * 4u, gc_rf32(p));
    gc_w8(RACE_G_LAP_INDEX + (u32)slot, (u8)(idx + 1));
}

/* ---- 0x800D2458 race_split_time (112 B) ---------------------------------- */
void race_split_time(s32 slot, f32 t)
{
    u32 o = (u32)slot * 4u;
    gc_wf32(RACE_G_SPLIT_SHOW + o, 6.0f);
    gc_wf32(RACE_G_SPLIT_TIME + o, t - gc_rf32(RACE_G_SPLIT_LAST + o));
    gc_wf32(RACE_G_SPLIT_LAST + o, t);
    call_format_time(t, RACE_G_SPLIT_TEXT + (u32)slot * 8u, 0x66);
}

/* ---- 0x800D24C8 race_passed_checkpoint (1120 B) --------------------------
 * `car` crossed the plane of its next checkpoint at race time t. */
void race_passed_checkpoint(u32 car, f32 t)
{
    const u32 h = RACE_CP_HDR;
    s16 last, slot;
    s32 lapped = 0;
    u32 ent;

    gc_w16(car + CAR_LAST_CP, gc_r16(car + CAR_NEXT_CP));
    last = gc_rs16(car + CAR_LAST_CP);
    slot = gc_rs16(car + CAR_SLOT);
    gc_w16(car + CAR_NEXT_CP, (u16)((last + 1 == gc_rs16(h + CPH_COUNT))
                                    ? gc_rs16(h + CPH_LOOP) : last + 1));
    if (gc_rs16(h + CPH_FINISH) == last && gc_rs8(car + CAR_LAPARMED) != 0 &&
        gc_rs32(RACE_G_GAME_MODE) != 1 && !(gc_r32(RACE_G_DEBUG_FLAGS) & 8)) {
        lapped = 1;
        gc_w8(car + CAR_LAPS, (u8)(gc_rs8(car + CAR_LAPS) + 1));
    }
    if (gc_rs8(car + CAR_LAPARMED) == 0 &&
        gc_rs16(h + CPH_BEFORE) == gc_rs16(car + CAR_LAST_CP))
        gc_w8(car + CAR_LAPARMED, 1);

    ent = RACE_SLOT_STATUS + (u32)slot * 8u;
    if (gc_r8(ent + 7) == 6) {                     /* local human player */
        s16 fin = gc_rs16(h + CPH_FINISH);
        s8 v;
        if (fin == gc_rs16(car + CAR_LAST_CP) && !(gc_r32(RACE_G_DEBUG_FLAGS) & 8)) {
            race_split_time(slot, t);
            fin = gc_rs16(h + CPH_FINISH);
        }
        v = (fin == gc_rs16(car + CAR_NEXT_CP));
        if (v) v = (gc_rs16(RACE_G_TOTAL_LAPS) == gc_rs8(car + CAR_LAPS) + 1);
        gc_w8(RACE_G_FINAL_LAP, (u8)v);
    }
    if (!lapped) return;

    race_lap_time_record(gc_rs16(car + CAR_SLOT), t);
    if (gc_rs16(RACE_G_TOTAL_LAPS) == gc_rs8(car + CAR_LAPS) &&
        gc_rs8(race_rec(slot) + REC_LOCKED) == 0)
        race_finish_place(gc_rs16(car + CAR_SLOT), t);

    if (gc_r8(ent + 7) != 6) return;
    if (gc_rs32(RACE_G_GAME_MODE) == 2 && slot != 0) return;
    {
        s16 total = gc_rs16(RACE_G_TOTAL_LAPS);
        s32 left = total - gc_rs8(car + CAR_LAPS);
        s8 old = gc_rs8(RACE_G_LAPS_LEFT);
        s8 now;
        gc_w8(RACE_G_LAPS_LEFT, (u8)(old < left ? old : left));
        if (total == gc_rs8(car + CAR_LAPS)) {
            u32 rec = race_rec(slot);
            if (gc_rs8(rec + REC_LOCKED) != -1) {
                s32 snd;
                gc_w8(RACE_G_FINISHED + (u32)slot, 1);
                gc_wf32(RACE_G_FINISH_CLOCK + (u32)slot * 4u, gc_rf32(RACE_G_CLOCK));
                switch (gc_rs8(rec + REC_PLACE)) {
                case 0:  snd = 0x40; break;
                case 1:  snd = 0x44; break;
                case 2:  snd = 0x43; break;
                default: snd = 0x41; break;
                }
                if (gc_rs8(RACE_G_SFX_ENABLE)) call_sfx(snd, slot, 1, 1);
                gc_w8(rec + REC_F308, 1);
                gc_w8(rec + REC_F309, 1);
                gc_w8(rec + REC_F311, (u8)(gc_r8(rec + REC_F311) | 1));
                gc_wf32(rec + REC_F30C, 0.0f);
                gc_w8(car + CAR_DONE_A, 1);
                gc_w8(car + CAR_DONE_B, 1);
                gc_w32(car + CAR_FLAGS, gc_r32(car + CAR_FLAGS) & ~8u);
                return;
            }
        }
        now = gc_rs8(RACE_G_LAPS_LEFT);
        if (old == now) return;
        if (now == 1) {
            if (gc_rs8(RACE_G_SFX_ENABLE)) call_sfx(0x4A, slot, 1, 1);   /* final lap */
        } else {
            call_hud_message(0, 2.0f, 1, 0, 2, now + 0x4F, 0x50);       /* N laps to go */
        }
    }
}

/* ---- 0x800F8EC8 race_check_checkpoints (1024 B) --------------------------
 * Per tick: odometer, checkpoint plane crossing (radius test in x/z, crossing
 * time interpolated inside the tick), then distance/placing and the "you are
 * in first place" call for the local player. */
void race_check_checkpoints(void)
{
    s16 i;
    for (i = 0; i < gc_rs16(RACE_G_NUM_PLAYERS); i++) {
        u32 rec = race_rec(i);
        u32 prev = RACE_PREV_POS + (u32)i * 12u;
        f32 d[3];
        u8 st;
        d[0] = gc_rf32(rec + REC_POS + 0) - gc_rf32(prev + 0);
        d[1] = gc_rf32(rec + REC_POS + 4) - gc_rf32(prev + 4);
        d[2] = gc_rf32(rec + REC_POS + 8) - gc_rf32(prev + 8);
        gc_wf32(rec + REC_ODO, gc_rf32(rec + REC_ODO) + race_vec_mag(d));
        gc_wf32(prev + 0, gc_rf32(rec + REC_POS + 0));
        gc_wf32(prev + 4, gc_rf32(rec + REC_POS + 4));
        gc_wf32(prev + 8, gc_rf32(rec + REC_POS + 8));

        st = gc_r8(RACE_SLOT_STATUS + (u32)i * 8u + 7);
        if (!(st == 0 || st == 6)) continue;
        if (gc_rs8(rec + REC_F358) != 0) continue;
        {
            u32 car = race_car(i);
            u32 cp;
            f32 dx, dy, dz, dot;
            s8 side;
            if (gc_rs16(car + CAR_RESPAWN) != -1) continue;
            cp = race_cp(gc_rs16(car + CAR_NEXT_CP));
            dx = gc_rf32(rec + REC_POS + 0) - gc_rf32(cp + CP_POS + 0);
            dy = gc_rf32(rec + REC_POS + 4) - gc_rf32(cp + CP_POS + 4);
            dz = gc_rf32(rec + REC_POS + 8) - gc_rf32(cp + CP_POS + 8);
            {
                f32 a = dx * gc_rf32(cp + CP_NORMAL + 0);
                f32 b = dy * gc_rf32(cp + CP_NORMAL + 4);
                f32 ab = a + b;
                f32 c = gc_rf32(cp + CP_NORMAL + 8) * dz;
                dot = c + ab;
            }
            side = (dot < 0.0f) ? -1 : 1;
            if (gc_rs8(car + CAR_CP_SIDE) != side) {
                f32 r2;
                gc_w8(car + CAR_CP_SIDE, (u8)side);
                r2 = dx * dx + dz * dz;
                if (r2 < (f32)gc_rs32(cp + CP_RADIUS2)) {
                    f32 frac = dot / (dot - gc_rf32(RACE_PREV_DOT + (u32)i * 4u));
                    f32 t = gc_rf32(rec + REC_TIME) - gc_rf32(RACE_G_TICK_DT) * frac;
                    race_passed_checkpoint(car, t);
                }
            }
            gc_wf32(RACE_PREV_DOT + (u32)i * 4u, dot);
        }
    }

    if (gc_rs32(RACE_G_GAME_MODE) == 1) return;
    call_distance_update();
    race_rank_update();

    {
        f32 lead = gc_rf32(RACE_G_LEAD_TIME);
        if (lead != 0.0f && 3.0f < gc_rf32(RACE_G_CLOCK) - lead)
            gc_wf32(RACE_G_LEAD_TIME, 0.0f);
    }
    if (gc_rs16(RACE_G_LEAD_ENABLE) != 1) { gc_w8(RACE_G_LEAD_FLAG, 0); return; }
    {
        u8 me = gc_r8(RACE_G_LOCAL_SLOT);
        if (gc_rs8(race_rec(me) + REC_PLACE) != 0 || (gc_r32(RACE_G_DEBUG_FLAGS) & 8)) {
            gc_w8(RACE_G_LEAD_FLAG, 0);
            return;
        }
        if (gc_rs8(RACE_G_LEAD_FLAG) == 0 && gc_rf32(RACE_G_LEAD_TIME) == 0.0f) {
            gc_wf32(RACE_G_LEAD_TIME, gc_rf32(RACE_G_CLOCK));
            if (gc_rs8(RACE_G_SFX_ENABLE)) call_sfx(0x10, me, 1, 1);
        }
        gc_w8(RACE_G_LEAD_FLAG, 1);
    }
}

/* ===========================================================================
 * Race distance (0x800ECC18 and helpers)
 * ========================================================================= */

/* ---- 0x80098A54: normalize in place, returns the length ------------------ */
f32 race_vec_normalize(f32 v[3])
{
    f32 xy = v[0] * v[0] + v[1] * v[1];
    f32 len = sqrtf(v[2] * v[2] + xy);
    if (len == 0.0f) {
        v[0] = 1.0f; v[1] = 0.0f; v[2] = 0.0f;
        return len;
    }
    {
        f32 inv = 1.0f / len;
        v[0] = v[0] * inv; v[1] = v[1] * inv; v[2] = v[2] * inv;
    }
    return len;
}

/* ---- 0x800CF604: is the car's distance tracked this tick? ---------------- */
s32 race_car_tracked(s32 slot)
{
    u32 car;
    s16 s = (s16)slot;
    if (gc_rs8(race_rec(s) + REC_F358) != 0) return 0;
    car = race_car(s);
    if (gc_rs8(car + CAR_F640) != 0) return 0;
    if (gc_rs16(car + CAR_RESPAWN) != -1) return 0;
    if (gc_rs8(car + CAR_DONE_B) == 0) return 0;
    return gc_rs8(car + CAR_F7DF) == 0;
}

static u32 road_node(s32 i)  { return gc_r32(RACE_ROAD + 4) + (u32)i * 6u; }
static u32 road_branch(s32 b) { return gc_r32(RACE_ROAD + 0xC) + (u32)b * 16u; }
static s16 cp_node(s32 c)    { return gc_rs16(race_cp(c) + CP_NODE); }

/* ---- 0x800B9F60: next node along the main road or a branch --------------- */
void race_road_next(s32 branch, s32 idx, s32* out_branch, s32* out_idx)
{
    if (branch < 0) {
        if (idx + 1 == (s32)gc_r16(RACE_ROAD))
            *out_idx = cp_node(gc_rs16(RACE_CP_HDR + CPH_LOOP));
        else
            *out_idx = idx + 1;
        if (out_branch) *out_branch = -1;
    } else {
        u32 br = road_branch(branch);
        if (idx + 1 == (s32)gc_r16(br + 0xA)) {
            *out_idx = gc_r16(br + 6);
            *out_branch = gc_rs8(br + 4);
        } else {
            *out_idx = idx + 1;
            *out_branch = branch;
        }
    }
}

/* horizontal length of one road step a -> b (dy forced to 0 in the ROM) */
static f32 road_step(s32 a, s32 b)
{
    u32 na = road_node(a), nb = road_node(b);
    f32 dx = (f32)(gc_rs16(nb + 0) - gc_rs16(na + 0));
    f32 dy = 0.0f;
    f32 dz = (f32)(gc_rs16(nb + 4) - gc_rs16(na + 4));
    f32 zz = dz * dz;
    f32 xy = dx * dx + dy * dy;
    return sqrtf(zz + xy);
}

/* ---- 0x800BA00C: road length from node `from` to node `to` --------------- */
f32 race_road_length(s32 from, s32 to)
{
    s32 end, i, nxt;
    f32 sum = 0.0f;
    if (to < from && to < cp_node(gc_rs16(RACE_CP_HDR + CPH_LOOP)))
        return -1.0f;
    end = (to < from) ? (s32)gc_r16(RACE_ROAD) : to;
    for (i = from; i < end; i++) {
        race_road_next(-1, i, NULL, &nxt);
        sum += road_step(i, nxt);
    }
    if (end != to) {
        for (i = cp_node(gc_rs16(RACE_CP_HDR + CPH_LOOP)); i < to; i++) {
            race_road_next(-1, i, NULL, &nxt);
            sum += road_step(i, nxt);
        }
    }
    return sum;
}

/* squared distance from integer car position p[] to a road node */
static f32 node_d2(u32 node, const s16 p[3])
{
    f32 dx = (f32)(gc_rs16(node + 0) - p[0]);
    f32 dy = (f32)(gc_rs16(node + 2) - p[1]);
    f32 dz = (f32)(gc_rs16(node + 4) - p[2]);
    f32 xy = dx * dx + dy * dy;
    return xy + dz * dz;
}

/* ---- 0x800ECC18 race_distance_update (2644 B) ----------------------------
 * For each tracked, unfinished car: find the nearest road node (5 nodes
 * ahead of the last one first; widen to the current branch, the current
 * checkpoint segment, every branch, then the whole road only while the best
 * squared distance stays above the thresholds), accept it only if it lies in
 * the car's current checkpoint segment, then
 *   REC_DIST = completed laps + checkpoint segments passed this lap
 *            + road length from the last checkpoint's node to the node
 *            + projection of the car onto the node's direction (x/z). */
void race_distance_update(void)
{
    const f32 near2 = gc_rf32(RACE_K_NEAR2);
    const f32 br2 = gc_rf32(RACE_K_BRANCH2);
    const u32 h = RACE_CP_HDR;
    s16 ci;
    for (ci = 0; ci < gc_rs8(RACE_G_NUM_CARS); ci++) {
        s16 slot = gc_rs16(race_car(ci) + CAR_SLOT);
        u32 car = race_car(slot);                 /* car indexed by slot */
        u32 rec;
        s16 p[3];
        f32 best2, along;
        s32 best = 0, bbr = -1, cur, k;
        if (!race_car_tracked(slot)) continue;
        rec = race_rec(slot);
        if (gc_rs8(rec + REC_LOCKED) == 1) continue;

        p[0] = (s16)(s32)gc_rf32(car + CAR_POS);
        p[1] = (s16)(s32)gc_rf32(car + CAR_POS + 4);
        p[2] = (s16)(s32)gc_rf32(car + CAR_POS + 8);
        best2 = gc_rf32(RACE_K_HUGE);

        cur = gc_rs16(rec + REC_MAINNODE);
        for (k = 0; k < 5; k++) {                 /* 5 nodes ahead on main road */
            f32 d2 = node_d2(road_node(cur), p);
            if (d2 < best2) { best2 = d2; best = cur; }
            race_road_next(-1, cur, NULL, &cur);
        }
        if (near2 < best2) {
            s32 b = gc_rs16(rec + REC_BRANCH);
            if (b >= 0) {                         /* along the current branch */
                s32 n = gc_rs16(rec + REC_NODE);
                s32 cnt = gc_r16(road_branch(b) + 0xA);
                s32 lim = (cnt - n < 6) ? (s16)cnt : (s16)(n + 5);
                for (k = n; k < lim; k++) {
                    u32 node = gc_r32(road_branch(gc_rs16(rec + REC_BRANCH)) + 0xC) + (u32)k * 6u;
                    f32 d2 = node_d2(node, p);
                    if (d2 < best2) { best = k; bbr = gc_rs16(rec + REC_BRANCH); best2 = d2; }
                }
            } else if (gc_rs16(rec + REC_NODE) != gc_rs16(rec + REC_MAINNODE)) {
                cur = gc_rs16(rec + REC_NODE);    /* 5 nodes from the last nearest */
                for (k = 0; k < 5; k++) {
                    f32 d2 = node_d2(road_node(cur), p);
                    if (d2 < best2) { best2 = d2; best = cur; bbr = -1; }
                    race_road_next(-1, cur, NULL, &cur);
                }
            }
        }
        if (gc_rf32(RACE_K_FAR2) < best2) {
            s16 nc = gc_rs16(car + CAR_NEXT_CP), lc = gc_rs16(car + CAR_LAST_CP);
            s32 s1 = (nc < lc) ? gc_rs16(RACE_ROAD) : cp_node(nc);
            s32 s0 = cp_node(lc);
            for (; s0 < s1; s0++) {               /* current checkpoint segment */
                f32 d2 = node_d2(road_node(s0), p);
                if (d2 < best2) {
                    best2 = d2; best = s0; bbr = -1;
                    if (d2 <= near2) break;
                }
            }
            if (s1 == s0) {
                s32 nb = gc_r8(RACE_ROAD + 8), a;
                for (a = 0; a < nb; a++) {        /* every branch */
                    u32 br = road_branch(a);
                    s32 n, j;
                    if (gc_r8(br + 0) == 2) continue;
                    n = gc_r16(br + 0xA);
                    for (j = 0; j < n; j++) {
                        f32 d2 = node_d2(gc_r32(br + 0xC) + (u32)j * 6u, p);
                        if (d2 < best2) {
                            best2 = d2; best = j; bbr = a;
                            if (d2 <= br2) break;
                        }
                    }
                    if (j < n) break;
                }
                if (a == nb) {                    /* whole main road, wrapping */
                    s32 s = gc_rs16(rec + REC_MAINNODE);
                    for (;;) {
                        f32 d2 = node_d2(road_node(s), p);
                        if (d2 < best2) {
                            best2 = d2; best = s; bbr = -1;
                            if (d2 <= near2) break;
                        }
                        s++;
                        if (!(s < (s32)gc_r16(RACE_ROAD))) s = 0;
                        if (s == gc_rs16(rec + REC_MAINNODE)) break;
                    }
                }
            }
        }
        gc_w16(rec + REC_BRANCH, (u16)bbr);
        gc_w16(rec + REC_NODE, (u16)best);
        if (gc_rf32(RACE_K_LOST2) < best2) continue;
        if (bbr >= 0) call_branch_remap(bbr, best, &bbr, &best);

        {
            s16 lc = gc_rs16(car + CAR_LAST_CP), nc;
            s32 lim;
            if (best < cp_node(lc)) continue;
            nc = gc_rs16(car + CAR_NEXT_CP);
            lim = (nc < lc) ? (s32)gc_r16(RACE_ROAD) : cp_node(nc);
            if (!(best < lim)) continue;
        }
        gc_w16(rec + REC_MAINNODE, (u16)best);
        if (gc_rs16(rec + REC_BRANCH) >= 0) {
            along = 0.0f;
        } else {
            s32 nxt;
            f32 dir[3], rx, rz;
            u32 na, nb;
            race_road_next(-1, best, NULL, &nxt);
            na = road_node(nxt); nb = road_node(best);
            /* the ROM also forms dir[1] = dy (overwritten with 0 before the
             * normalize) and rel[1] = car y - node y (never read): not
             * observable, so not written here (mutation: docs/066 sec. 13) */
            dir[0] = (f32)(gc_rs16(na) - gc_rs16(nb));
            dir[1] = 0.0f;
            dir[2] = (f32)(gc_rs16(na + 4) - gc_rs16(nb + 4));
            race_vec_normalize(dir);
            rx = gc_rf32(car + CAR_POS) - (f32)gc_rs16(nb);
            rz = gc_rf32(car + CAR_POS + 8) - (f32)gc_rs16(nb + 4);
            {
                f32 zz = dir[2] * rz;
                f32 xx = rx * dir[0];
                along = zz + xx;
            }
        }
        gc_wf32(rec + REC_DIST, 0.0f);
        {
            s32 laps = gc_rs8(car + CAR_LAPS), j, v0;
            if (laps > 0) {
                f32 lapd = (f32)(laps - 1) * gc_rf32(RACE_G_LAP_LENGTH);
                f32 add = gc_rf32(RACE_G_LAP1_LENGTH) + lapd;
                s16 lc = gc_rs16(car + CAR_LAST_CP);
                s16 fin = gc_rs16(h + CPH_FINISH);
                gc_wf32(rec + REC_DIST, gc_rf32(rec + REC_DIST) + add);
                v0 = (lc < fin) ? gc_rs16(h + CPH_COUNT) : lc;
                for (j = fin; j < v0; j++)
                    gc_wf32(rec + REC_DIST, gc_rf32(rec + REC_DIST) + gc_rf32(race_cp(j) + CP_SEGLEN));
                if (v0 != gc_rs16(car + CAR_LAST_CP)) {
                    for (j = gc_rs16(h + CPH_LOOP); j < gc_rs16(car + CAR_LAST_CP); j++)
                        gc_wf32(rec + REC_DIST, gc_rf32(rec + REC_DIST) + gc_rf32(race_cp(j) + CP_SEGLEN));
                }
            } else {
                for (j = 0; j < gc_rs16(car + CAR_LAST_CP); j++)
                    gc_wf32(rec + REC_DIST, gc_rf32(rec + REC_DIST) + gc_rf32(race_cp(j) + CP_SEGLEN));
            }
        }
        {
            f32 rl = race_road_length(cp_node(gc_rs16(car + CAR_LAST_CP)), best);
            gc_wf32(rec + REC_DIST, gc_rf32(rec + REC_DIST) + rl);
            gc_wf32(rec + REC_DIST, gc_rf32(rec + REC_DIST) + along);
        }
    }
}

/* ===========================================================================
 * Race start / clock
 * ========================================================================= */

/* ---- 0x800EC270 race_record_init (136 B) ---------------------------------
 *   rec+0x338 = 0; rec+0x314 = rec+0x318 = 0.0; rec+0x33A = -1;
 *   rec+0x334 = race clock; AI cars (car+0x7CC == 1) take a round-robin
 *   0..3 value into rec+0x33C/+0x33E, others get rec+0x33C = 0;
 *   lap counting is armed at once when the arming checkpoint is 0;
 *   road search restarts from node 0 on the main road. */
void race_record_init(u32 car, u32 rec)
{
    gc_w16(rec + 0x338, 0);
    gc_wf32(rec + 0x314, 0.0f);
    gc_wf32(rec + 0x318, 0.0f);
    gc_w16(rec + 0x33A, 0xFFFF);
    gc_wf32(rec + 0x334, gc_rf32(RACE_G_RACE_CLOCK));
    if (gc_rs8(car + CAR_KIND) == 1) {
        s32 v = gc_rs32(RACE_G_RR_COUNTER);
        gc_w16(rec + 0x33C, (u16)v);
        gc_w16(rec + 0x33E, (u16)v);
        v++;
        gc_w32(RACE_G_RR_COUNTER, (u32)(v < 4 ? v : 0));
    } else {
        gc_w16(rec + 0x33C, 0);
    }
    if (gc_rs16(RACE_CP_HDR + CPH_BEFORE) == 0)
        gc_w8(car + CAR_LAPARMED, 1);
    gc_w16(rec + REC_BRANCH, 0xFFFF);
    gc_w16(rec + REC_NODE, 0);
    gc_w16(rec + REC_MAINNODE, 0);
}

/* ---- race clock fragment of 0x800E6AF8 ----------------------------------- */
void race_clock_tick(void)
{
    s32 n;
    if (gc_r16(RACE_G_RUNNING) == 0) return;
    n = gc_rs32(RACE_G_TICKS) + 1;
    gc_w32(RACE_G_TICKS, (u32)n);
    gc_wf32(RACE_G_RACE_CLOCK, (f32)n * gc_rf32(RACE_G_TICK_LEN));
}

/* ---- 0x800D4D84 race_car_snapshot (120 B) -------------------------------- */
void race_car_snapshot(s32 car_index, s32 unused)
{
    u32 car = race_car(car_index);
    f32 k = gc_rf32(car + 0x7F4);
    (void)unused;                               /* a1 spilled, never read */
    gc_wf32(car + 0x734, gc_rf32(car + 0x214));
    gc_wf32(car + 0x738, gc_rf32(car + 0x218));
    gc_wf32(car + 0x73C, gc_rf32(car + 0x21C));
    gc_wf32(car + 0x740, gc_rf32(car + 0x220) * k);
    gc_wf32(car + 0x744, gc_rf32(car + 0x224) * k);
    gc_wf32(car + 0x748, gc_rf32(car + 0x228) * k);
    gc_wf32(car + 0x74C, gc_rf32(car + 0x22C));
    gc_wf32(car + 0x750, gc_rf32(car + 0x230));
    gc_wf32(car + 0x754, gc_rf32(car + 0x234));
}

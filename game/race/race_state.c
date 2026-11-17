/*
 * race_state — the race phase of the game state machine.
 *
 * race_state_update advances the requested state (gstate_next, 0x801174B8; the
 * state switch applies it to the game state at 0x801174B4) and calls the per-frame
 * race update. The state bits, first match wins: 0x00040000 set-up begin;
 * 0x00080000 set-up; 0x00200000 pre-GO grid and countdown; 0x00100000 GO (sets the
 * deadline, requests racing); 0x00400000 racing (checkpoints and end checks);
 * 0x01000000 results; 0x02000000 and 0x00800000 call their own routines. Every
 * viewport is updated in states with 0x00600000 set. snd_master_volume_queue is given 3.0 as
 * its amount because f22 still holds the 3.0 loaded for the every-three-seconds
 * test (the music fade time).
 *
 * ROM: 0x800FBF88 (2672 bytes)
 */
#include "runtime/pp_rt.h"
#include "race/race.h"

#define G_STATE     0x801174B4u
#define G_REQ       0x801174B8u
#define G_MODE      0x8014A110u
#define G_NHUMANS   0x8014A108u
#define G_CLOCK     0x801543CCu
#define G_LASTPING  0x8014401Cu
#define G_OVER      0x8013FECBu
#define G_OVER2     0x80142690u
#define G_ELIM      0x80142760u
#define G_CARS      0x8014A250u
#define G_PREC      0x80152818u
#define G_INPUT     0x8014A118u
#define G_TEAM      0x80152734u
#define G_FIRST     0x801146F0u

static void deadline(f32 s) { pp_call_v(0x800014F0u, "f", "func_800014F0", 1, pp_af(s)); }
static s32 deadline_passed(void) { return (s32)pp_call_i(0x800015BCu, "", "func_800015BC", 0); }
/* the ROM sets a0 = 0, a1 = 1 before the jal; 0x800C813C passes both through
 * to 0x800A377C, which homes and branches on a1 (0x800A37B4, 0x800A3A44):
 * signature "ii" */
static void ping(void) { pp_call_v(0x800C813Cu, "ii", "pak_note_scan", 2, pp_ai(0), pp_ai(1)); }
static void over(void) { pp_st_s8(G_OVER, 1); pp_st_s8(G_OVER2, 1); }
static void sfx(s32 id, s32 b) { pp_call_v(0x800B61A8u, "iiii", "sfx_play", 4, pp_ai((u32)id), pp_ai(0), pp_ai((u32)b), pp_ai(0)); }
static void end_race(void)
{
    pp_call_v(0x800D510Cu, "", "func_800D510C", 0);
    pp_call_v(0x800D58CCu, "", "race_hud_release", 0);
}
static void music_fade(void)     /* 0x800F7F3C + 0x800C9210 (s1 1, s2 0, f20 0.0, f22 3.0) */
{
    pp_call_v(0x800C9210u, "ffii", "snd_master_volume_queue", 4, pp_af(0.0f), pp_af(3.0f), pp_ai(1), pp_ai(0));   /* IPA f20,f22,s1,s2 */
}

static void pre_go(void)
{
    if (pp_ld_s8(0x80114650u) != 0) return;
    pp_call_v(0x800F8D9Cu, "", "func_800F8D9C", 0);
    pp_call_v(0x800EC0DCu, "", "race_frame_players", 0);
    pp_call_v(0x800BD2C8u, "", "tex_anim_update", 0);
    pp_call_v(0x800BEAA0u, "i", "race_car_object_hit_test", 1, pp_ai((u32)(s32)pp_ld_s16(G_CARS + 0x7C6)));
    if (pp_ld_s8(G_FIRST) != 0) {
        deadline(3.5f);
        pp_call_v(0x800E762Cu, "i", "race_clock_preset", 1, pp_ai((u32)pp_f2i_s32(3.5f * pp_ld_f32(0x8002AFB4u))));
        pp_st_s8(G_FIRST, 0);
    }
    pp_call_v(0x800FBF2Cu, "", "race_countdown", 0);
    pp_call_v(0x800FBE30u, "", "countdown_player_noop", 0);
    ping();
}

static void go(void)
{
    s32 m = pp_ld_s32(G_MODE);
    if (m == 1) deadline(1800.0f);
    else if (m == 4) deadline(pp_ld_s32(0x801407BCu) == 0 ? (f32)(pp_ld_s32(0x80140804u) * 60) : 600.0f);
    else if (m == 5) deadline(300.0f);
    else if (m == 6) deadline(pp_ld_s32(0x80140B08u) == 1 ? (f32)(pp_ld_s32(0x80140BD8u) * 60) : 1200.0f);
    else deadline(pp_call_f(0x800FBED8u, "", "race_time_limit", 0));
    sfx(0x4E, 1);
    pp_call_v(0x800D6160u, "i", "music_start_selected", 1, pp_ai(0));
    pp_call_v(0x800FBE60u, "", "race_go_reset", 0);
    pp_st_u32(G_REQ, 0x400000u);                                 /* GO */
    pp_st_f32(G_LASTPING, pp_ld_f32(G_CLOCK));
}

/* race over (0x8013FECB set): wait for the finishers, then end */
static void over_wait(void)
{
    s32 ok = 1;
    for (s32 i = 0; i < pp_ld_s16(G_NHUMANS); i++)
        if (pp_ld_s8(G_ELIM) == 0 && pp_call_i(0x800CF604u, "i", "race_car_tracked", 1, pp_ai((u32)(s32)(s16)i)) == 0) ok = 0;
    if (pp_call_i(0x800E7DD0u, "", "race_all_finished_check", 0) != 0 && ok) {
        if (pp_ld_s32(G_MODE) == 4) pp_call_v(0x800F7F3Cu, "", "results_sort", 0);
        pp_st_u32(G_REQ, 0x1000000u);
        end_race();
    }
    if (deadline_passed() == 0) {
        s32 m = pp_ld_s32(G_MODE);
        if (m != 4 && m != 5 && m != 6) { pp_st_s8(G_OVER, 0); pp_st_s8(G_OVER2, 0); }
    }
}

static void stunt_end(void)
{
    switch (pp_ld_s32(0x801407BCu)) {
    case 0:
        if (deadline_passed()) over();
        break;
    case 1: {
        s32 n = pp_ld_s16(G_NHUMANS), lim = pp_ld_s32(0x80140A00u);
        for (s32 i = 0; i < n; i++)
            if (pp_ld_s32(0x80152038u + (u32)i * 0x78u + 0x14) >= lim) over();
        break;
    }
    case 2: {
        s32 n = pp_ld_s16(G_NHUMANS), lim = pp_ld_s32(0x80140AD8u), cnt = 0;
        for (s32 i = 0; i < n; i++) {
            u32 rec = G_PREC + (u32)i * 0x3B8u;
            if (pp_ld_u16(pp_ld_u32(rec + 0x380) + 0x40) >= lim) { pp_st_s8(rec + 0x359, 1); cnt++; }
        }
        if (cnt == n) over();
        break;
    }
    }
}

static void battle_end(void)
{
    s32 b = pp_ld_s32(0x80140B08u);
    if (b != 0) {
        if (b == 1 && deadline_passed()) {
            pp_call_v(0x800F7F3Cu, "", "results_sort", 0);
            over();
        }
        return;
    }
    pp_call_v(0x80002790u, "iii", "func_80002790", 3, pp_ai(0x8015256Cu), pp_ai(0), pp_ai(4));
    for (s32 i = 0; i < pp_ld_s16(G_NHUMANS); i++) {
        u32 t = 0x8015256Cu + (u32)(s32)pp_ld_s8(0x8012E67Cu + (u32)i);
        pp_st_s8(t, (s8)(pp_ld_s8(t) + pp_ld_s8(G_PREC + (u32)i * 0x3B8u + 0x3A3)));
    }
    for (u32 t = 0x8015256Cu; t != 0x80152570u; t++) {
        if (pp_ld_s8(0x80114654u) == 0 && pp_ld_s32(0x80142510u) == pp_ld_s8(t) + 1) {
            pp_st_s8(0x80114654u, 1);
            sfx(2, 2);
        }
        if (!(pp_ld_s8(t) < pp_ld_s32(0x80142510u))) {
            pp_call_v(0x800F7F3Cu, "", "results_sort", 0);
            over();
        }
    }
}

static void lap_end(void)          /* modes 0, 1, 3: the local players' laps */
{
    s32 n = pp_ld_s16(G_NHUMANS);
    for (s32 i = 0; i < n; i++)
        if (pp_ld_s8(G_PREC + pp_ld_u8(G_INPUT + (u32)i * 0x4Cu) * 0x3B8u + 0xEF) == 0) return;
    pp_st_s32(0x80143F10u, 0);
    s32 team = pp_ld_s16(G_TEAM);
    for (s32 i = 0; i < n; i++)
        if (team == pp_ld_s8(G_CARS + (u32)i * 0x808u + 0x7E8)) pp_st_s32(0x80143F10u, 1);
    /* the ROM tests the 0x8013FECB value it loaded before the mode switch (0 on this path) */
    if (pp_ld_s8(G_ELIM) != 0) pp_st_f32(0x801525F4u, 0.0f);
    pp_st_s8(G_OVER, 1);
    pp_call_v(0x800F7F3Cu, "", "results_sort", 0);
    music_fade();
}

static void other_end(void)        /* any other mode: the deadline ends the race */
{
    if (!deadline_passed()) return;
    if (pp_ld_s8(G_OVER) == 0) {
        pp_st_s8(G_OVER, 1);
        pp_call_v(0x800F7F3Cu, "", "results_sort", 0);
        music_fade();
    }
    s32 n = pp_ld_s16(G_NHUMANS), team = pp_ld_s16(G_TEAM);
    for (s32 i = 0; i < n; i++) {
        u32 slot = pp_ld_u8(G_INPUT + (u32)i * 0x4Cu);
        if (team == pp_ld_s8(G_CARS + slot * 0x808u + 0x7E8)) continue;
        int quiet = 0;
        if (pp_ld_s32(G_MODE) == 2) {
            u32 r = pp_ld_u32(0x80152698u + slot * 4u);
            if (r && pp_ld_s8(pp_ld_u32(pp_ld_u32(pp_ld_u32(r) + 0x28)) + 5) >= 0) quiet = 1;   /* replay playing */
        }
        if (!quiet) sfx(0x16, 1);
        pp_st_s8(G_OVER2, 1);
        break;
    }
}

static void racing(void)
{
    if (pp_ld_f32(G_LASTPING) + 3.0f < pp_ld_f32(G_CLOCK)) {
        ping();
        pp_st_f32(G_LASTPING, pp_ld_f32(G_CLOCK));
    }
    pp_call_v(0x800FA9B4u, "", "race_frame_update", 0);
    pp_call_v(0x800FBE30u, "", "countdown_player_noop", 0);
    if (pp_ld_s8(0x80142699u) != 0) {
        pp_call_v(0x800F7F3Cu, "", "results_sort", 0);
        pp_st_u32(G_REQ, 0x1000000u);
        end_race();
        return;
    }
    if (pp_ld_s8(G_OVER) != 0) { over_wait(); return; }
    s32 m = pp_ld_s32(G_MODE);
    if (m == 4) stunt_end();
    else if (m == 6) battle_end();
    else if (m == 0 || m == 1 || m == 3) lap_end();
    else other_end();
}

static void results(void)
{
    for (s32 i = 0; i < pp_ld_s8(0x80152744u); i++) {
        u32 rec = G_PREC + (u32)i * 0x3B8u;
        pp_call_v(0x800D5828u, "i", "car_sound_reset", 1, pp_ai((u32)(s32)pp_ld_s16(G_CARS + (u32)i * 0x808u + 0x7C6)));
        pp_st_s32(rec + 0xE8, pp_ld_s32(rec + 0xE8) & ~8);
        pp_call_v(0x800B0180u, "i", "car_effects_update", 1, pp_ai((u32)(s32)pp_ld_s8(rec + 0x35B)));
    }
    pp_call_v(0x800D5798u, "", "func_800D5798", 0);
    pp_call_v(0x800D5374u, "", "snd_listeners_free", 0);
    deadline(4.0f);
    pp_st_u32(G_REQ, 0x2000000u);
}

/* 0x800FBF88 */
void race_state_update(void)
{
    u32 v = pp_ld_u32(G_STATE);
    if (v & 0x40000u) {
        pp_st_s32(0x801174BCu, 1);
        pp_call_v(0x800C9BE0u, "", "func_800C9BE0", 0);
        pp_call_v(0x800FAF6Cu, "", "race_slot_configs_assign", 0);
        pp_st_s8(0x80150F14u, pp_ld_s8(0x80150EFCu));
        pp_st_u32(G_REQ, 0x80000u);
        goto setup;
    }
    if (v & 0x80000u) {
setup:
        if (pp_call_i(0x800FB2C8u, "ii", "race_prepare_step", 2, pp_ai(1), pp_ai(0)) != 0) {
            pp_st_s8(G_FIRST, 1);
            pp_st_u32(G_REQ, 0x200000u);
            pp_call_v(0x800B6138u, "", "controller_and_player_input_clear", 0);   /* a0 = 0 in the ROM; never read */
            pre_go();
        } else {
            ping();
        }
    } else if (v & 0x200000u) pre_go();
    else if (v & 0x100000u) go();
    else if (v & 0x400000u) racing();
    else if (v & 0x1000000u) results();
    else if (v & 0x2000000u) pp_call_v(0x800F64D4u, "", "results_screen_step", 0);
    else if (v & 0x800000u) pp_call_v(0x800F8B70u, "", "func_800F8B70", 0);

    if (pp_ld_u32(G_STATE) & 0x600000u) {
        u32 vp = 0x80150B94u;
        for (s32 i = 0; i < pp_ld_s16(0x80151AD0u); i++, vp += 0x98u)
            pp_call_v(0x800AB18Cu, "ii", "view_fog_update", 2, pp_ai((u32)i), pp_ai(vp));
    }
}

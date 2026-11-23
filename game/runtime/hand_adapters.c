/*
 * hand_adapters — argument adapters for hand-written ports that run on the RDRAM mirror.
 *
 * Where a function has a hand-written port, that port stays the primary implementation. These
 * adapters give the dispatcher (after pp_hand_install()) and the oracle's cross-check a uniform
 * entry point: arguments arrive as N64 values (pointers are N64 addresses into gc_rdram) and
 * results go back as N64 values. The hand ports call other subsystems through hook tables
 * (race_hooks) that default to a loud GC_STUB; pp_hand_install_hooks() points them at
 * the ported C functions directly (sfx_play, hud_message, format_time, music_get, music_set); the others stay loud
 * stubs. Covered: the game/race hand ports (13 of its 14 ROM functions; 0x800D1CE0 has no
 * generated twin) and the race/battle sim step 0x800E6AF8. To add one: write
 * PPRet hand_NAME(const PPArg *a), add a PPPortInfo with the same address, signature and return
 * as the generated pp_info_<name> and origin 'h', list it in pp_hand_registry[], and add the .c
 * file to HAND_SRCS in the Makefile.
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
#include <stdio.h>
#include "native/types.h"
#include "native/nat.h"
#include "race/race.h"
void race_passed_checkpoint(Car *car, f32 t);
void pp_race_record_init(Car *car, CarData *rec);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);                       /* memory/snd_play.c */
u32 pp_event_post(s32 type, f32 delay, s32 func, s32 data, s32 _a_nargs, ...);  /* memory/event_post.c */
s32 pp_time_to_digits(f32 value, u8 *out, u8 format);                            /* hud/time_to_digits.c */
/* racebattle hand ports without a generated twin: compiled into this
 * translation unit because ported/Makefile's HAND_SRCS lists only race.c
 * (ported/ outside hand/ is not ours); libgamecore.a builds them as their
 * own objects for production. */
#include "../race/sim_step.c"
#include "boot/boot_vi.h"

/* ---- hook forwarders (race_hooks -> pp_call) ---------------------------- */
static void fwd_sfx_play(s32 id, s32 slot, s32 a2, s32 a3)
{
    (void)pp_snd_play((u32)id, (u32)slot, (u32)a2, (u8)a3);
}
static void fwd_hud_message(s32 a0, f32 a1, s32 a2, s32 a3, s32 s10, s32 s14, s32 s18)
{
    (void)pp_event_post(a0, a1, a2, a3, s10, s14, s18);
}
static void fwd_format_time(f32 t, u32 dst, s32 mode)
{
    (void)pp_time_to_digits(t, (u8 *)nat_map_host(dst), (u8)mode);
}
static f32 fwd_music_get(void) { return viGetTimeToDeadline(); }
static void fwd_music_set(f32 v) { bv_deadline_add(v); }

void pp_hand_install_hooks(void)
{
    race_hooks.sfx_play = fwd_sfx_play;
    race_hooks.hud_message = fwd_hud_message;
    race_hooks.format_time = fwd_format_time;
    race_hooks.music_get = fwd_music_get;
    race_hooks.music_set = fwd_music_set;
    /* distance_update: NULL = the hand race_distance_update(); branch_remap:
     * not decompiled anywhere -> stays a loud stub (diverges if reached). */
}

/* ---- helpers -------------------------------------------------------------- */
static void ld_vec3(u32 a, f32 v[3]) { v[0] = pp_ld_f32(a); v[1] = pp_ld_f32(a + 4); v[2] = pp_ld_f32(a + 8); }
static void st_vec3(u32 a, const f32 v[3]) { pp_st_f32(a, v[0]); pp_st_f32(a + 4, v[1]); pp_st_f32(a + 8, v[2]); }
static int g_hooks_done;
#define HOOKS() do { if (!g_hooks_done) { g_hooks_done = 1; pp_hand_install_hooks(); } } while (0)
#define RET0 PPRet r; memset(&r, 0, sizeof r)

/* ---- race (game/race/race.c) -------------------------------- */
static PPRet hand_race_check_checkpoints(const PPArg *a) { RET0; (void)a; HOOKS(); race_check_checkpoints(); return r; }
static PPRet hand_race_passed_checkpoint(const PPArg *a) { RET0; HOOKS(); race_passed_checkpoint((Car *)nat_ptr(a[0].v.i), a[1].v.f); return r; }
static PPRet hand_race_rank_update(const PPArg *a) { RET0; (void)a; HOOKS(); race_rank_update(); return r; }
static PPRet hand_race_lap_time_record(const PPArg *a) { RET0; HOOKS(); race_lap_time_record((s32)a[0].v.i, a[1].v.f); return r; }
static PPRet hand_race_split_time(const PPArg *a) { RET0; HOOKS(); race_split_time((s32)a[0].v.i, a[1].v.f); return r; }
static PPRet hand_race_distance_update(const PPArg *a) { RET0; (void)a; HOOKS(); race_distance_update(); return r; }
static PPRet hand_race_road_length(const PPArg *a) { RET0; HOOKS(); r.f = race_road_length((s32)a[0].v.i, (s32)a[1].v.i); return r; }
static PPRet hand_race_vec_normalize(const PPArg *a)
{
    RET0; HOOKS();
    f32 v[3];
    ld_vec3(a[0].v.i, v);
    r.f = race_vec_normalize(v);
    st_vec3(a[0].v.i, v);
    return r;
}
static PPRet hand_race_record_init(const PPArg *a) { RET0; HOOKS(); pp_race_record_init((Car *)nat_ptr(a[0].v.i), (CarData *)nat_ptr(a[1].v.i)); return r; }
static PPRet hand_race_vec_mag(const PPArg *a) { RET0; HOOKS(); f32 v[3]; ld_vec3(a[0].v.i, v); r.f = race_vec_mag(v); return r; }
/* whole sim step (validated by race/test/oracle_hand.c) */
static PPRet hand_race_sim_step(const PPArg *a) { RET0; (void)a; race_sim_step(); return r; }

#define H(nm, ad, sg, rt, fn) static const PPPortInfo hi_##fn = { nm, ad, sg, rt, 32, fn, 'h' };
H("race_check_checkpoints", 0x800F8EC8u, "", 'v', hand_race_check_checkpoints)
H("race_passed_checkpoint", 0x800D24C8u, "if", 'v', hand_race_passed_checkpoint)
H("race_rank_update", 0x800D1AB0u, "", 'v', hand_race_rank_update)   /* not registered: see pp_hand_builtin */
static const PPPortInfo *const pp_hand_demoted[] __attribute__((unused)) = { &hi_hand_race_rank_update, 0 };
H("race_lap_time_record", 0x800D2054u, "if", 'v', hand_race_lap_time_record)
H("race_split_time", 0x800D2458u, "if", 'v', hand_race_split_time)
H("race_distance_update", 0x800ECC18u, "", 'v', hand_race_distance_update)
H("race_road_length", 0x800BA00Cu, "ii", 'f', hand_race_road_length)
/* race_car_tracked, race_car_snapshot: native, registry entries in race/race_car_tracked.c, race/race_car_snapshot.c */
extern const PPPortInfo pp_info_race_car_tracked, pp_info_race_car_snapshot, pp_info_race_road_next;
H("vec3_normalize_safe", 0x80098A54u, "i", 'f', hand_race_vec_normalize)
H("race_record_init", 0x800EC270u, "ii", 'v', hand_race_record_init)
H("vec3_length", 0x8008B3C8u, "i", 'f', hand_race_vec_mag)
H("race_sim_step", 0x800E6AF8u, "", 'v', hand_race_sim_step)

static const PPPortInfo *const pp_hand_builtin[] = {
    /* race_rank_update (0x800D1AB0) DEMOTED by the merge: the
     * generated race_rank_update (ROM arrays pinned at their stack offsets) agrees
     * with the ROM on all 92 oracle lines; the hand port diverged on 20 (the
     * STACKOOB perturbations: n > 8 overruns its host arrays list[8]/dist[8],
     * which crashed the -x cross-check once callees ran at the ROM's sp).
     * Hand ports win only where they agree on the oracle. */
    &hi_hand_race_check_checkpoints, &hi_hand_race_passed_checkpoint,
    &hi_hand_race_lap_time_record, &hi_hand_race_split_time, &hi_hand_race_distance_update,
    &hi_hand_race_road_length, &pp_info_race_road_next, &pp_info_race_car_tracked,
    &hi_hand_race_vec_normalize, &pp_info_race_car_snapshot, &hi_hand_race_record_init,
    &hi_hand_race_vec_mag, &hi_hand_race_sim_step,
    0 };

/* ---- the dispatch table: built-ins + every discovered lane ------------------ */
#define PP_HAND_MAX 1024
static const PPPortInfo *g_hand_tab[PP_HAND_MAX + 1];
static int g_hand_n;
static const PPPortInfo *g_rep[PP_HAND_MAX][2];   /* replaced (was, now): the registry check */
static int g_nrep;
int pp_hand_replacements(const PPPortInfo **was, const PPPortInfo **now, int max)
{
    for (int i = 0; i < g_nrep && i < max && i < PP_HAND_MAX; i++) { was[i] = g_rep[i][0]; now[i] = g_rep[i][1]; }
    return g_nrep;
}

/* provenance of every entry (shipped-port audit): the registration source label
 * (pp_hand_add_list_from) or, without one, the code address of the registering call
 * (symbolized by the consumer, e.g. boot_list_ports). Parallel to g_hand_tab. */
static const char *g_hand_src[PP_HAND_MAX + 1];
static const void *g_hand_pc[PP_HAND_MAX + 1];
static const char *g_cur_src;
static void hand_add(const PPPortInfo *info, const char *src, const void *pc)
{
    if (!info) return;
    for (int i = 0; i < g_hand_n; i++)
        if (g_hand_tab[i]->addr == info->addr) {
            if (g_hand_tab[i] == info) return;   /* the same entry installed twice (e.g. a lane table + an app list): no-op */
            fprintf(stderr, "hand: 0x%08X %s replaced by %s\n", info->addr, g_hand_tab[i]->name, info->name);
            if (g_nrep < PP_HAND_MAX) { g_rep[g_nrep][0] = g_hand_tab[i]; g_rep[g_nrep][1] = info; }
            g_nrep++;
            g_hand_tab[i] = info;
            g_hand_src[i] = src;
            g_hand_pc[i] = pc;
            return;
        }
    if (g_hand_n >= PP_HAND_MAX) { fprintf(stderr, "hand: table full, %s dropped\n", info->name); return; }
    g_hand_src[g_hand_n] = src;
    g_hand_pc[g_hand_n] = pc;
    g_hand_tab[g_hand_n++] = info;
    g_hand_tab[g_hand_n] = NULL;
}
void pp_hand_add(const PPPortInfo *info)
{
    hand_add(info, g_cur_src, g_cur_src ? NULL : __builtin_return_address(0));
}
static void hand_add_list(const PPPortInfo *const *list, const char *src, const void *pc)
{
    for (; list && *list; list++) hand_add(*list, src, src ? NULL : pc);
}
void pp_hand_add_list(const PPPortInfo *const *list)
{
    hand_add_list(list, g_cur_src, __builtin_return_address(0));
}
void pp_hand_add_list_from(const char *src, const PPPortInfo *const *list)
{
    hand_add_list(list, src, __builtin_return_address(0));
}
void pp_hand_set_source(const char *src) { g_cur_src = src; }
int pp_hand_source(const PPPortInfo *info, const char **src, const void **pc)
{
    for (int i = 0; i < g_hand_n; i++)
        if (g_hand_tab[i] == info) { if (src) *src = g_hand_src[i]; if (pc) *pc = g_hand_pc[i]; return 1; }
    return 0;
}
int pp_hand_count(void) { return g_hand_n; }

/* generated by the Makefile from the hand/<key>_adapters.c glob ($(BUILD)/gen_hand/hand_discovered.c) */
void pp_hand_discovered_register(void);

void pp_hand_install(void)
{
    static int done;
    pp_hand_table = g_hand_tab;
    if (done) return;
    done = 1;
    pp_hand_add_list_from("game/runtime/hand_adapters.c (built-ins)", pp_hand_builtin);
    pp_hand_install_hooks();
    g_hooks_done = 1;
    pp_hand_discovered_register();
}

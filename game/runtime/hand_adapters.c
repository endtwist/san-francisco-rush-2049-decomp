/*
 * hand_adapters — the hand-port table that pp_call looks in before the registry, the race hooks, and the discovered adapter lists.
 *
 * pp_hand_install() fills the table from the built-in entry (vec3_length, whose race_vec_mag port the rom_calls.h wrapper reaches
 * by ROM address) and from the lists the subsystems register (hand_discovered.c). It also points the race hooks (race_hooks) at the
 * ported C functions directly (sfx_play, hud_message, format_time, music_get, music_set); the other hooks stay loud stubs.
 *
 * ROM: none (C helper)
 */
#include <stdio.h>
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"
#include "race/race.h"
u32 snd_play(u32 index, u32 other, u32 value, u8 mode);                       /* memory/snd_play.c */
u32 pp_event_post(s32 type, f32 delay, s32 func, s32 data, s32 _a_nargs, ...);  /* memory/event_post.c */
s32 pp_time_to_digits(f32 value, u8 *out, u8 format);                            /* hud/time_to_digits.c */
#include "boot/boot_vi.h"
#include "runtime/pp_mem.h"

/* ---- race hook forwarders ------------------------------------------------- */
static void fwd_sfx_play(s32 id, s32 slot, s32 a2, s32 a3)
{
    (void)snd_play((u32)id, (u32)slot, (u32)a2, (u8)a3);
}
static void fwd_hud_message(s32 a0, f32 a1, s32 a2, s32 a3, s32 s10, s32 s14, s32 s18)
{
    (void)pp_event_post(a0, a1, a2, a3, s10, s14, s18);
}
static void fwd_format_time(f32 t, u32 dst, s32 mode)
{
    (void)pp_time_to_digits(t, (u8 *)n64_map_host(dst), (u8)mode);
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
    /* distance_update: NULL = the hand race_distance_update(); branch_remap: not decompiled anywhere, stays a loud stub */
}

static int g_hooks_done;

/* ---- vec3_length (0x8008B3C8): the race lane's race_vec_mag ---------------- */
static PPRet hand_race_vec_mag(const PPArg *a)
{
    PPRet r;
    f32 v[3];

    memset(&r, 0, sizeof r);
    if (!g_hooks_done) {
        g_hooks_done = 1;
        pp_hand_install_hooks();
    }
    v[0] = pp_ld_f32(a[0].v.i);
    v[1] = pp_ld_f32(a[0].v.i + 4);
    v[2] = pp_ld_f32(a[0].v.i + 8);
    r.f = race_vec_mag(v);
    return r;
}

static const PPPortInfo hi_hand_race_vec_mag = { "vec3_length", 0x8008B3C8u, "i", 'f', 32, hand_race_vec_mag, 'h' };

static const PPPortInfo *const pp_hand_builtin[] = { &hi_hand_race_vec_mag, 0 };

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

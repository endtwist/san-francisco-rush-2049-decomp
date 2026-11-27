/* ============================================================================
 * game/race/test_race.c — validation of the decompiled race logic.
 *
 * Ground truth: per-frame RDRAM captures of a real 6-car, 3-lap Track 1 race
 * run in mupen64plus (tools/race/emu/m64race.c, references/race-rules.md):
 *   fixture  game/race/fixtures/race1_events.fix (every frame pair where a
 *            race output changes + controls; tools/race/make_fixture.py)
 *   full     /tmp/m64-race/trace_race1.bin (all 6,900 frames; optional, SKIP
 *            if missing)
 *
 * Replay method for a consecutive pair (k-1, k):
 *   1. load frame k into the mirror (inputs: car/record positions, race
 *      time, statuses, ...)
 *   2. put back frame k-1's value of every field race_check_checkpoints and
 *      its callees write (checkpoint/lap/side/armed fields, odometer, prev
 *      pos/dot, race distance + road node fields, place, lock, finish time,
 *      finish flags, lead/lap globals)
 *   3. run race_check_checkpoints() once (one 1/30 s tick per frame), which
 *      runs the decompiled race_distance_update and race_rank_update too
 *   4. require every written field to equal frame k bit-for-bit.
 * Rank check alone (every frame): set places to garbage, run
 * race_rank_update(), require frame k's places for unlocked cars.
 *
 * What this replay does NOT exercise (and test/oracle_race.c does, against
 * the ROM code on synthetic states): the in-race arming write of
 * race_passed_checkpoint (car+0x7DC 0 -> 1 at checkpoint CPH_BEFORE). Every
 * captured track has CPH_BEFORE == 0, so race_record_init arms all cars at
 * race start; the replay reports the number of in-race arming events seen in
 * the ground truth (0) instead of claiming that path.
 * ==========================================================================*/
#include "../tools/native/harness/nat_ser.h"
#include "race.h"
#include "test/race_mirror.h"
#include "test/race_mirror.h"
#include "../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

/* the typed entry of race_record_init (race_init.c: Car *, CarData *) over the objects the state's address map gives for the mirror's addresses */
void pp_race_record_init(void *car, void *rec);
void *nat_map_host(u32 n64);
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NCARS 6

typedef struct { u32 addr, len; } Range;

/* ---- output field list (what the decompiled code writes) ---------------- */
/* shared = also written by other ROM code in the same tick (per-car update
 * update_model rewrites car+0x7D4 bits / +0x7EA / rec+0x30C every frame): such a
 * field is loaded from frame k and must come out unchanged unless the
 * decompiled code legitimately writes it (human finish branch only). */
typedef struct { u32 addr; u32 len; const char* name; int slot; int shared; } Field;
static Field g_out[256];
static int g_nout;
static void add_field(u32 a, u32 n, const char* name, int slot, int shared)
{
    g_out[g_nout].addr = a; g_out[g_nout].len = n; g_out[g_nout].shared = shared;
    g_out[g_nout].name = name; g_out[g_nout].slot = slot; g_nout++;
}
#define add_out(a, n, name, slot)    add_field(a, n, name, slot, 0)
#define add_shared(a, n, name, slot) add_field(a, n, name, slot, 1)
static void build_outputs(int with_distance)
{
    int i;
    g_nout = 0;
    for (i = 0; i < NCARS; i++) {
        u32 c = race_car(i), r = race_rec(i);
        add_out(c + CAR_LAST_CP, 2, "car.last_cp", i);
        add_out(c + CAR_NEXT_CP, 2, "car.next_cp", i);
        add_out(c + CAR_LAPS, 1, "car.laps", i);
        add_out(c + CAR_CP_SIDE, 1, "car.cp_side", i);
        add_out(c + CAR_LAPARMED, 1, "car.lap_armed", i);
        add_shared(c + CAR_DONE_A, 2, "car.done_ab", i);
        add_shared(c + CAR_FLAGS, 4, "car.flags7D4", i);
        add_out(r + REC_ODO, 4, "rec.odometer", i);
        if (with_distance) {
            add_out(r + REC_DIST, 4, "rec.distance", i);
            add_out(r + REC_BRANCH, 6, "rec.branch/node/mainnode", i);
        }
        add_out(r + REC_PLACE, 1, "rec.place", i);
        add_out(r + REC_LOCKED, 1, "rec.locked", i);
        add_out(r + REC_FINTIME, 4, "rec.finish_time", i);
        add_shared(r + REC_PL_ACTIVE, 2, "rec.f308", i);
        add_shared(r + REC_COLLIDE_TIME, 4, "rec.f30C", i);
        add_shared(r + REC_COLLIDE_COUNT, 1, "rec.f311", i);
        add_out(RACE_PREV_POS + (u32)i * 12u, 12, "prev_pos", i);
        add_out(RACE_PREV_DOT + (u32)i * 4u, 4, "prev_dot", i);
        add_out(RACE_G_FINISH_CLOCK + (u32)i * 4u, 4, "finish_clock", i);
        add_out(RACE_G_FINISHED + (u32)i, 1, "finished", i);
    }
    add_out(RACE_G_LAPS_LEFT, 2, "laps_left/final_lap", -1);
    add_out(RACE_G_LEAD_TIME, 4, "lead_time", -1);
    add_out(RACE_G_LEAD_FLAG, 1, "lead_flag", -1);
    add_out(RACE_G_MUSIC_DONE, 1, "music_done", -1);
}

/* ---- hooks: record calls instead of stubbing ---------------------------- */
static int g_sfx_calls, g_hud_calls, g_dist_calls;
static void hk_sfx(s32 id, s32 slot, s32 a2, s32 a3) { (void)id; (void)slot; (void)a2; (void)a3; g_sfx_calls++; }
static void hk_hud(s32 a0, f32 a1, s32 a2, s32 a3, s32 s10, s32 s14, s32 s18)
{ (void)a0; (void)a1; (void)a2; (void)a3; (void)s10; (void)s14; (void)s18; g_hud_calls++; }
static void hk_fmt(f32 t, u32 d, s32 m) { (void)t; (void)d; (void)m; }
static int g_use_distance = 1;   /* 0: REC_DIST taken from frame k (no road data) */
static void hk_dist(void) { g_dist_calls++; if (g_use_distance) race_distance_update(); }
static f32  hk_mget(void) { return 0.0f; }
static void hk_mset(f32 v) { (void)v; }

/* ---- frame snapshots ---------------------------------------------------- */
typedef struct {
    int nr;
    Range r[128];
    u32 bytes;                       /* payload bytes per frame */
} Layout;

static void snap_load(const Layout* L, const u8* p)
{
    int i;
    for (i = 0; i < L->nr; i++) { gc_write(L->r[i].addr, p, L->r[i].len); p += L->r[i].len; }
}
/* copy field (addr,len) value out of a snapshot payload into dst */
static int snap_field(const Layout* L, const u8* p, u32 a, u32 n, u8* dst)
{
    int i;
    for (i = 0; i < L->nr; i++) {
        if (a >= L->r[i].addr && a + n <= L->r[i].addr + L->r[i].len) {
            memcpy(dst, p + (a - L->r[i].addr), n);
            return 1;
        }
        p += L->r[i].len;
    }
    return 0;
}

/* per-track road graph blocks (fixture trailer "TRKS"), keyed by the
 * checkpoint header word 0 (track id) */
typedef struct { s32 id; int n; u32 addr[4], len[4]; u8* data[4]; } TrackRoad;
static TrackRoad g_tracks[16];
static int g_ntracks, g_cur_track = -9999, g_track_missing;
static int load_track_road(void)
{
    s32 id = gc_rs16(RACE_CP_HDR);
    int t, b;
    if (g_ntracks == 0) return 1;              /* single-track fixture: static blocks */
    if (id == g_cur_track) return 1;
    for (t = 0; t < g_ntracks; t++) {
        if (g_tracks[t].id != id) continue;
        for (b = 0; b < g_tracks[t].n; b++) gc_write(g_tracks[t].addr[b], g_tracks[t].data[b], g_tracks[t].len[b]);
        g_cur_track = id;
        return 1;
    }
    g_track_missing++;
    return 0;
}

static int g_pairs, g_pair_fail, g_crossings, g_rank_frames, g_rank_fail, g_lap_events, g_finish_events, g_arm_events;
static int g_field_fail[256];
static int g_human_laps;         /* laps recorded for slot 0 (RACE_G_LAP_INDEX) in validated pairs */

/* respawn frames: the respawn path (race_car_reset -> race_respawn_place, NOT
 * decompiled) sets rec+0x358 / car+0x6C4 (and the crash flag car+0x640
 * changes) after this tick's checkpoint pass
 * and itself calls race_passed_checkpoint when it re-places the car. Pairs
 * where either field is non-idle in k-1 or k are replayed and reported, but
 * excluded from the pass/fail count. */
static int is_respawn_pair(const Layout* L, const u8* prev, const u8* cur)
{
    int i;
    for (i = 0; i < NCARS; i++) {
        u8 a, b, c[2], d[2];
        snap_field(L, prev, race_rec(i) + REC_CLEAR, 1, &a);
        snap_field(L, cur, race_rec(i) + REC_CLEAR, 1, &b);
        snap_field(L, prev, race_car(i) + CAR_RESPAWN, 2, c);
        snap_field(L, cur, race_car(i) + CAR_RESPAWN, 2, d);
        if (a || b || c[0] != 0xFF || c[1] != 0xFF || d[0] != 0xFF || d[1] != 0xFF) return 1;
        /* car+0x640 (crash flag, read by race_car_tracked) is also set
         * after this tick's race pass in the frame it changes */
        snap_field(L, prev, race_car(i) + CAR_ENABLED, 1, &a);
        snap_field(L, cur, race_car(i) + CAR_ENABLED, 1, &b);
        if (a != b) return 1;
    }
    return 0;
}
static int g_resp_pairs, g_resp_fail, g_skip_pairs;
/* race start / track load between k-1 and k: not a tick of this code */
static int is_discontinuity(const Layout* L, const u8* prev, const u8* cur)
{
    u8 a[2], b[2], c[2], d[2];
    snap_field(L, prev, RACE_G_RUNNING, 2, a);
    snap_field(L, cur, RACE_G_RUNNING, 2, b);
    snap_field(L, prev, RACE_CP_HDR, 2, c);
    snap_field(L, cur, RACE_CP_HDR, 2, d);
    return !(a[0] | a[1]) || !(b[0] | b[1]) || memcmp(c, d, 2) != 0;
}

static void replay_pair(const Layout* L, const u8* prev, const u8* cur, u32 k, int verbose)
{
    u8 want[64], before[64];
    int f, bad = 0;
    int resp;
    if (is_discontinuity(L, prev, cur)) { g_skip_pairs++; return; }
    resp = is_respawn_pair(L, prev, cur);
    if (resp) verbose = 0;
    snap_load(L, cur);
    if (!load_track_road()) return;
    for (f = 0; f < g_nout; f++) {
        if (g_out[f].shared) continue;
        if (!snap_field(L, prev, g_out[f].addr, g_out[f].len, before)) {
            fprintf(stderr, "fixture lacks output field %s\n", g_out[f].name); exit(2);
        }
        gc_write(g_out[f].addr, before, g_out[f].len);
    }
    /* count events in ground truth (validated pairs only) */
    for (f = 0; f < g_nout && !resp; f++) {
        snap_field(L, prev, g_out[f].addr, g_out[f].len, before);
        snap_field(L, cur, g_out[f].addr, g_out[f].len, want);
        if (memcmp(before, want, g_out[f].len) != 0) {
            if (!strcmp(g_out[f].name, "car.next_cp")) g_crossings++;
            if (!strcmp(g_out[f].name, "car.laps")) g_lap_events++;
            if (!strcmp(g_out[f].name, "rec.locked")) g_finish_events++;
            if (!strcmp(g_out[f].name, "car.lap_armed")) g_arm_events++;
            if (!strcmp(g_out[f].name, "lap_index") && g_out[f].slot == 0) g_human_laps++;
        }
    }
    race_check_checkpoints();
    for (f = 0; f < g_nout; f++) {
        snap_field(L, cur, g_out[f].addr, g_out[f].len, want);
        if (memcmp(gc_ptr(g_out[f].addr, g_out[f].len), want, g_out[f].len) != 0) {
            bad++;
            if (resp) continue;
            g_field_fail[f]++;
            if (verbose && g_field_fail[f] <= 3) {
                u32 j;
                printf("  frame %u %s[%d]: got ", k, g_out[f].name, g_out[f].slot);
                for (j = 0; j < g_out[f].len; j++) printf("%02x", gc_ptr(g_out[f].addr, g_out[f].len)[j]);
                printf(" want ");
                for (j = 0; j < g_out[f].len; j++) printf("%02x", want[j]);
                printf("\n");
            }
        }
    }
    if (resp) { g_resp_pairs++; if (bad) g_resp_fail++; return; }
    g_pairs++;
    if (bad) g_pair_fail++;
}

/* race clock: frame k's RACE_G_RACE_CLOCK must equal two race_clock_tick()
 * calls from frame k-1 (tick count recovered from k-1's clock; framecount
 * itself is outside the captured ranges). */
static int g_clock_pairs, g_clock_fail;
static void clock_pair(const Layout* L, const u8* prev, const u8* cur)
{
    u8 b[4];
    f32 t0, dt;
    if (is_discontinuity(L, prev, cur)) return;
    snap_load(L, cur);
    snap_field(L, prev, RACE_G_RACE_CLOCK, 4, b);
    t0 = gc_bef32(b);
    dt = gc_rf32(RACE_G_TICK_LEN);
    gc_w32(RACE_G_TICKS, (u32)(s32)(t0 / dt + 0.5f));
    gc_wf32(RACE_G_RACE_CLOCK, -1.0f);
    race_clock_tick();
    race_clock_tick();
    snap_field(L, cur, RACE_G_RACE_CLOCK, 4, b);
    g_clock_pairs++;
    if (memcmp(gc_ptr(RACE_G_RACE_CLOCK, 4), b, 4) != 0) g_clock_fail++;
}

/* race start (RUNNING 0 -> 1): race_record_init (race_record_init) for cars
 * 0..n-1 in order must reproduce the init-owned fields that nothing else
 * rewrites before the frame ends: rec+0x33A, +0x33C/+0x33E (round-robin,
 * counter start recovered from car 0's value), branch/node/mainnode and
 * car+0x7DC. (+0x314/+0x318/+0x334/+0x338 are rewritten by the AI later in
 * the same frame and are not compared.) */
static int g_init_races, g_init_fail;
static void init_pair(const Layout* L, const u8* prev, const u8* cur)
{
    u8 a[2], b[2], want[8];
    int i, n, bad = 0;
    snap_field(L, prev, RACE_G_RUNNING, 2, a);
    snap_field(L, cur, RACE_G_RUNNING, 2, b);
    if ((a[0] | a[1]) || !(b[0] | b[1])) return;
    snap_load(L, cur);
    n = gc_rs8(RACE_G_NUM_CARS);
    gc_w32(RACE_G_RR_COUNTER, (u32)gc_rs16(race_rec(0) + 0x33C));
    for (i = 0; i < n && i < NCARS; i++) {
        u32 c = race_car(i), r = race_rec(i);
        gc_w16(r + 0x33A, 0x1234); gc_w16(r + 0x33C, 0x1234); gc_w16(r + 0x33E, 0x1234);
        gc_w16(r + REC_BRANCH, 0x1234); gc_w16(r + REC_NODE, 0x1234); gc_w16(r + REC_MAINNODE, 0x1234);
        gc_w8(c + CAR_LAPARMED, 0);
        pp_race_record_init(nat_map_host(c), nat_map_host(r));
        snap_field(L, cur, r + 0x33A, 6, want);
        if (memcmp(gc_ptr(r + 0x33A, 6), want, 6)) bad++;
        snap_field(L, cur, r + REC_BRANCH, 6, want);
        if (memcmp(gc_ptr(r + REC_BRANCH, 6), want, 6)) bad++;
        snap_field(L, cur, c + CAR_LAPARMED, 1, want);
        if (gc_r8(c + CAR_LAPARMED) != want[0]) bad++;
    }
    g_init_races++;
    if (bad) { g_init_fail++; printf("  race start init mismatch (%d fields)\n", bad); }
}

static int g_snap_cars, g_snap_fail;
/* run on consecutive pairs that are not a race start (the first tick of a
 * race places the cars after the per-car update ran) */
static int is_discontinuity(const Layout* L, const u8* prev, const u8* cur);
static void snapshot_frame(const Layout* L, const u8* cur)
{
    int i;
    u8 want[0x24];
    snap_load(L, cur);
    if (gc_r16(RACE_G_RUNNING) == 0) return;
    for (i = 0; i < NCARS; i++) {
        u32 c = race_car(i);
        if (!snap_field(L, cur, c + 0x734, 0x24, want)) return;
        memset(gc_ptr(c + 0x734, 0x24), 0xEE, 0x24);
        race_car_snapshot(i, 0);
        g_snap_cars++;
        if (memcmp(gc_ptr(c + 0x734, 0x24), want, 0x24)) {
            g_snap_fail++;
            if (g_snap_fail <= 3) printf("  snapshot mismatch car %d clock %.4f\n", i, gc_rf32(RACE_G_RACE_CLOCK));
        }
    }
}

static void rank_frame(const Layout* L, const u8* cur)
{
    int s, bad = 0;
    u8 want;
    snap_load(L, cur);
    if (gc_r16(RACE_G_RUNNING) == 0) return;      /* no race tick (menus, countdown gaps) */
    for (s = 0; s < NCARS; s++)
        if (gc_rs8(race_rec(s) + REC_LOCKED) != 1) gc_w8(race_rec(s) + REC_PLACE, 0x7F);
    race_rank_update();
    for (s = 0; s < NCARS; s++) {
        snap_field(L, cur, race_rec(s) + REC_PLACE, 1, &want);
        if (gc_r8(race_rec(s) + REC_PLACE) != want) bad++;
    }
    g_rank_frames++;
    if (bad) {
        g_rank_fail++;
        if (g_rank_fail <= 4) {
            printf("  rank mismatch: running=%d places got", gc_r16(RACE_G_RUNNING));
            for (s = 0; s < NCARS; s++) printf(" %d", gc_rs8(race_rec(s) + REC_PLACE));
            printf(" want");
            for (s = 0; s < NCARS; s++) { snap_field(L, cur, race_rec(s) + REC_PLACE, 1, &want); printf(" %d", (s8)want); }
            printf(" locked");
            for (s = 0; s < NCARS; s++) printf(" %d", gc_rs8(race_rec(s) + REC_LOCKED));
            printf(" out");
            for (s = 0; s < NCARS; s++) printf(" %d", gc_rs8(race_rec(s) + REC_OUT));
            printf("\n");
        }
    }
}

/* ---- fixture (RACEFIX1) ------------------------------------------------- */
static int run_fixture(const char* path)
{
    FILE* f = fopen(path, "rb");
    char magic[8];
    u8 b4[8];
    u32 i, n, nfr;
    Layout L;
    u8 *prev, *cur, *frames_all = NULL;
    u32 prevk = 0xFFFFFFFFu;
    if (!f) { printf("SKIP: fixture %s missing\n", path); return 0; }
    if (fread(magic, 1, 8, f) != 8 || memcmp(magic, "RACEFIX1", 8)) { fprintf(stderr, "bad fixture\n"); return 1; }
    fread(b4, 1, 4, f); n = gc_be32(b4);
    for (i = 0; i < n; i++) {                          /* static blocks */
        u32 a, len; u8* buf;
        fread(b4, 1, 8, f); a = gc_be32(b4); len = gc_be32(b4 + 4);
        buf = malloc(len); fread(buf, 1, len, f);
        gc_write(a, buf, len);
        free(buf);
    }
    fread(b4, 1, 4, f); L.nr = (int)gc_be32(b4); L.bytes = 0;
    for (i = 0; i < (u32)L.nr; i++) {
        fread(b4, 1, 8, f); L.r[i].addr = gc_be32(b4); L.r[i].len = gc_be32(b4 + 4); L.bytes += L.r[i].len;
    }
    fread(b4, 1, 4, f); nfr = gc_be32(b4);
    {
        u8* all = malloc((size_t)nfr * (8 + L.bytes));
        if (fread(all, 8 + L.bytes, nfr, f) != nfr) { fprintf(stderr, "short fixture\n"); return 1; }
        frames_all = all;
    }
    {   /* optional per-track road trailer */
        char tag[4];
        if (fread(tag, 1, 4, f) == 4 && !memcmp(tag, "TRKS", 4)) {
            u32 nt, t, b;
            fread(b4, 1, 4, f); nt = gc_be32(b4);
            for (t = 0; t < nt && g_ntracks < 16; t++) {
                TrackRoad* tr = &g_tracks[g_ntracks++];
                u32 nb;
                fread(b4, 1, 8, f); tr->id = (s32)gc_be32(b4); nb = gc_be32(b4 + 4);
                tr->n = (int)nb;
                for (b = 0; b < nb && b < 4; b++) {
                    fread(b4, 1, 8, f); tr->addr[b] = gc_be32(b4); tr->len[b] = gc_be32(b4 + 4);
                    tr->data[b] = malloc(tr->len[b]); fread(tr->data[b], 1, tr->len[b], f);
                }
            }
        }
    }
    fclose(f);
    g_cur_track = -9999;
    prev = malloc(L.bytes); cur = malloc(L.bytes);
    for (i = 0; i < nfr; i++) {
        const u8* rec = frames_all + (size_t)i * (8 + L.bytes);
        u32 k = gc_be32(rec);
        memcpy(cur, rec + 8, L.bytes);
        rank_frame(&L, cur);
        if (prevk != 0xFFFFFFFFu && k == prevk + 1) { replay_pair(&L, prev, cur, k, 1); clock_pair(&L, prev, cur); init_pair(&L, prev, cur);
            if (!is_discontinuity(&L, prev, cur)) snapshot_frame(&L, cur); }
        memcpy(prev, cur, L.bytes); prevk = k;
    }
    free(prev); free(cur); free(frames_all);
    return 0;
}

/* ---- raw m64race trace (all frames) ------------------------------------- */
static const Range k_trace_ranges[] = {
    {0x8002EB80, 0x20}, {0x8010FFC0, 0x740}, {0x8014A100, 0x41A0}, {0x80151C00, 0x2C00},
    /* references/race-rules.md human-lap traces ("lapranges 1" in the capture driver) add: */
    {0x80142740, 0x40}, {0x80142AC8, 0x20}, {0x80144018, 0x08}, {0x80144DA8, 0x20}, {0x80149A78, 0x100}};
static int g_trace_nr = 4;       /* 4 = classic trace, 9 = human-lap trace */
static int run_trace(const char* path, u32 debug_flags)
{
    FILE* f = fopen(path, "rb");
    Layout L;
    u32 recsz = 0, i, k = 0;
    u8 *raw, *prev, *cur;
    if (!f) { printf("SKIP: full trace %s missing (fixture replay still ran)\n", path); return -1; }
    L.nr = g_trace_nr; L.bytes = 0;
    for (i = 0; i < (u32)g_trace_nr; i++) { L.r[i] = k_trace_ranges[i]; L.bytes += L.r[i].len; }
    recsz = 8 + L.bytes;
    raw = malloc(recsz); prev = malloc(L.bytes); cur = malloc(L.bytes);
    while (fread(raw, 1, recsz, f) == recsz) {
        memcpy(cur, raw + 8, L.bytes);
        gc_deswap_words(cur, L.bytes);
        gc_w32(RACE_G_DEBUG_FLAGS, debug_flags);
        rank_frame(&L, cur);
        if (k > 0) { replay_pair(&L, prev, cur, k, 1); clock_pair(&L, prev, cur); init_pair(&L, prev, cur);
            if (!is_discontinuity(&L, prev, cur)) snapshot_frame(&L, cur); }
        memcpy(prev, cur, L.bytes);
        k++;
    }
    free(raw); free(prev); free(cur); fclose(f);
    return (int)k;
}

static void report(const char* what)
{
    int f;
    printf("%s: %d frame pairs replayed, %d mismatching; %d checkpoint crossings, %d laps, %d finishes in ground truth\n",
           what, g_pairs, g_pair_fail, g_crossings, g_lap_events, g_finish_events);
    printf("%s: in-race lap-arming changes in ground truth: %d (arming path covered by oracle_race, not here)\n", what, g_arm_events);
    printf("%s: rank check %d frames, %d mismatching\n", what, g_rank_frames, g_rank_fail);
    printf("%s: %d respawn pairs excluded (%d differ: the respawn pass is not replayed here; 0x800D3B28 is validated by oracle_hand), %d race-start/idle pairs skipped\n", what, g_resp_pairs, g_resp_fail, g_skip_pairs);
    for (f = 0; f < g_nout; f++)
        if (g_field_fail[f]) printf("  field %s[%d]: %d mismatches\n", g_out[f].name, g_out[f].slot, g_field_fail[f]);
    printf("%s: race clock %d pairs, %d mismatching\n", what, g_clock_pairs, g_clock_fail);
    printf("%s: car snapshot %d car-frames, %d mismatching\n", what, g_snap_cars, g_snap_fail);
    GC_CHECK(g_snap_cars > 0 && g_snap_fail == 0, "race_car_snapshot (0x800D4D84) matches every car-frame");
    GC_CHECK(g_clock_pairs > 0 && g_clock_fail == 0, "race clock = ticks * 1/60 every frame");
    GC_CHECK(g_pairs > 0, "replayed at least one frame pair");
    GC_CHECK(g_pair_fail == 0, "every replayed frame pair matches the emulator");
    GC_CHECK(g_rank_fail == 0, "race_rank_update matches every frame");
}

static void reset_counts(void)
{
    g_resp_pairs = g_resp_fail = g_skip_pairs = 0; g_init_races = g_init_fail = 0; g_snap_cars = g_snap_fail = 0; g_clock_pairs = g_clock_fail = 0;
    g_pairs = g_pair_fail = g_crossings = g_rank_frames = g_rank_fail = g_lap_events = g_finish_events = g_arm_events = 0;
    memset(g_field_fail, 0, sizeof g_field_fail);
}

int main(int argc, char** argv)
{
    const char* fix = argc > 1 ? argv[1] : "fixtures/race1_events.fix";
    const char* trace = argc > 2 ? argv[2] : "/tmp/m64-race/trace_race1.bin";
    const char* afix = argc > 3 ? argv[3] : "fixtures/attract_events.fix";
    const char* atrace = argc > 4 ? argv[4] : "/tmp/m64-race/trace_attract.bin";
    u32 dbg;
    gc_rdram_init();
    race_hooks.sfx_play = hk_sfx; race_hooks.hud_message = hk_hud; race_hooks.format_time = hk_fmt;
    race_hooks.distance_update = hk_dist; race_hooks.music_get = hk_mget; race_hooks.music_set = hk_mset;

    /* 1. Track 1 player race: full logic incl. decompiled distance */
    build_outputs(1);
    g_use_distance = 1;
    if (run_fixture(fix)) return 1;
    if (g_pairs) {
        report("race1 fixture");
        GC_CHECK(g_crossings >= 70, "fixture covers >=70 checkpoint crossings (76 outside respawn frames)");
        GC_CHECK(g_lap_events >= 15, "fixture covers >=15 lap completions");
        GC_CHECK(g_finish_events >= 5, "fixture covers the 5 AI finishes");
    }
    dbg = gc_r32(RACE_G_DEBUG_FLAGS);   /* static from the fixture (full dump) */
    reset_counts();
    if (run_trace(trace, dbg) > 0) report("race1 full trace");

    /* 1b. references/race-rules.md: Track 1 race with the local player (slot 0) driven by the
     *     capture driver's autopilot (dumps/race/trace_human_auto.bin, 9,257
     *     frames, 3 laps + finish): the human-only paths of
     *     race_passed_checkpoint, race_lap_time_record (race_lap_time_record) and
     *     race_split_time (race_split_time) against the emulator. Same track as
     *     the race1 fixture, whose road graph is loaded. */
    if (argc > 5) {
        int sl;
        build_outputs(1);
        for (sl = 0; sl < 4; sl++) {        /* per local player (max 4); the words after slot 3 are other data */
            add_out(RACE_G_LAP_INDEX + (u32)sl, 1, "lap_index", sl);
            add_out(RACE_G_LAP_TIMES + (u32)sl * 32u, 32, "lap_times", sl);
            add_out(RACE_G_BEST_LAP + (u32)sl * 4u, 4, "best_lap", sl);
            add_out(RACE_G_SPLIT_TIME + (u32)sl * 4u, 4, "split_time", sl);
            add_out(RACE_G_SPLIT_LAST + (u32)sl * 4u, 4, "split_last", sl);
        }
        g_use_distance = 1;
        reset_counts();
        g_human_laps = 0;
        g_trace_nr = 9;
        if (run_trace(argv[5], dbg) > 0) {
            report("human autopilot trace");
            printf("human autopilot trace: laps recorded for the local player %d\n", g_human_laps);
            GC_CHECK(g_human_laps >= 3, "human lap-time records (0x800D2054) replayed for 3 laps");
            GC_CHECK(g_finish_events >= 1, "human finish replayed");
        }
        g_trace_nr = 4;
    }

    /* 2. seven attract-mode demo races on 6 tracks (from boot): full logic
     *    incl. distance, road graph per track from the fixture trailer */
    build_outputs(1);
    g_use_distance = 1;
    g_ntracks = 0;
    reset_counts();
    if (run_fixture(afix)) return 1;
    if (g_pairs) {
        report("attract fixture");
        printf("attract fixture: race starts %d, init mismatching %d\n", g_init_races, g_init_fail);
        GC_CHECK(g_crossings >= 60, "attract fixture covers >=60 checkpoint crossings");
        GC_CHECK(g_init_races >= 6 && g_init_fail == 0, "race_record_init matches every race start (fixture)");
    }
    dbg = gc_r32(RACE_G_DEBUG_FLAGS);   /* attract demo: 0x8 = lap counting off */
    reset_counts();
    g_cur_track = -9999;
    if (run_trace(atrace, dbg) > 0) {
        report("attract full trace");
        printf("attract full trace: race starts %d, init mismatching %d\n", g_init_races, g_init_fail);
        GC_CHECK(g_init_races >= 6 && g_init_fail == 0, "race_record_init matches every race start");
    }
    GC_CHECK(g_track_missing == 0, "road graph available for every replayed track");
    printf("hooks: distance_update %d calls, sfx %d, hud %d\n", g_dist_calls, g_sfx_calls, g_hud_calls);
    return gc_test_summary("race");
}

/* ============================================================================
 * game/race/test/oracle_race.c — differential test: decompiled C vs the
 * ORIGINAL ROM machine code, run by the mipsi R4300 interpreter on the same
 * start state.
 *
 * Why this exists ( "race" refuted claims): the emulator replay in
 * test_race.c never drives two things:
 *   - race_passed_checkpoint's in-race arming write (car+0x7DC = 1 when the
 *     car passes checkpoint CPH_BEFORE while unarmed). Every captured track
 *     has CPH_BEFORE == 0, so race_record_init arms every car at race start
 *     and the in-race path never runs;
 *   - race_rank_update's selection sort on unusual inputs (ties, permuted
 *     slots, locked/out cars, fewer cars).
 * Here both functions (and, through them, race_finish_place,
 * race_lap_time_record and race_split_time, all run as ROM code) are executed
 * on thousands of synthetic states derived from a real mid-race RDRAM image,
 * once as ROM code and once as C, and every byte of the touched RDRAM pages
 * plus the sequence and arguments of every external call (sfx, HUD banner,
 * split formatter, music get/set) must match.
 *
 * Base state: fixtures/oracle_base.fix = the 4 KB pages of a real RDRAM dump
 * (player race on Track 1, /tmp/m64-race/probe_player_race.st.bin, human in
 * slot 0) that the ROM code touches over the whole case set. It is cut by
 *     oracle_race --make <full dump> <out.fix>
 * which runs the same deterministic cases with a page-touch map. In test mode
 * any touch outside the fixture pages is a failure (fixture incomplete).
 *
 * Limits: the external callees are hooked (not run) on both sides; this is
 * synthetic-input validation against the ROM code, not an emulator
 * observation of those states.
 * ==========================================================================*/
#include "../tools/native/harness/n64_ser.h"
#include "../race.h"
#include "race_mirror.h"
#include "mipsi.h"
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

/* race_passed_checkpoint takes the typed car (race.c); the car is the object the state's address map gives for the mirror's address */
void race_passed_checkpoint(void *car, f32 t);
void *n64_map_host(u32 n64);
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PAGE 4096u
#define NPAGES (GC_RDRAM_SIZE / PAGE)

#define ROM_RANK      0x800D1AB0u
#define ROM_PASSED    0x800D24C8u
#define ROM_SFX       0x80092360u
#define ROM_HUD       0x800D197Cu
#define ROM_FMT       0x800D2128u
#define ROM_MGET      0x80001578u
#define ROM_MSET      0x8000153Cu
#define MUSIC_VOL     0x3EC00000u   /* 0.375f returned by the music_get hook */

static u8* g_base;               /* 8 MB start image */

/* ROM branch-outcome coverage of the two functions under test (references/race-rules.md,
 * same rule as oracle_hand.c: every conditional branch taken and not taken) */
#define PASSED_SIZE   0x460u
#define RANK_SIZE     0x1C0u
static u8 g_cov_passed[PASSED_SIZE / 4], g_cov_rank[RANK_SIZE / 4];
static int is_cond_branch(u32 w)
{
    u32 op = w >> 26, rt = (w >> 16) & 31;
    if (op == 1) return rt <= 3 || (rt >= 16 && rt <= 19);
    if (op == 4 && ((w >> 21) & 31) == 0 && rt == 0) return 0;
    if (op >= 4 && op <= 7) return 1;
    if (op >= 20 && op <= 23) return 1;
    if (op == 17 && ((w >> 21) & 31) == 8) return 1;
    return 0;
}
static void cover_report(const char* name, u32 addr, u32 size, const u8* cov)
{
    int nb = 0, seen = 0, exec = 0, n = (int)(size / 4), i;
    for (i = 0; i < n; i++) {
        u32 o = (addr & 0x1FFFFFFFu) + 4 * (u32)i;
        u32 w = (u32)mipsi_mem[o] << 24 | (u32)mipsi_mem[o + 1] << 16 | (u32)mipsi_mem[o + 2] << 8 | mipsi_mem[o + 3];
        if (cov[i] & 1) exec++;
        if (!is_cond_branch(w)) continue;
        nb++;
        seen += ((cov[i] & 2) != 0) + ((cov[i] & 4) != 0);
        if (!((cov[i] & 2) && (cov[i] & 4)))
            printf("  unexecuted outcome %s 0x%08X %s\n", name, addr + 4 * (u32)i, !(cov[i] & 1) ? "unexec" : !(cov[i] & 2) ? "never-taken" : "never-fallthrough");
    }
    printf("COVER %s 0x%08X branches %d outcomes %d/%d = %.1f%%  insns %d/%d\n", name, addr, nb, seen, 2 * nb,
           nb ? 100.0 * seen / (2 * nb) : 100.0, exec, n);
}
static u8 g_have[NPAGES];        /* pages present in the base image */
static u8 g_touch[NPAGES];

/* ---- call logs ---------------------------------------------------------- */
typedef struct { u32 fn, v[7]; } Call;
typedef struct { int n; Call c[16]; } Log;
static Log g_logc, g_logr;
static void log_add(Log* L, u32 fn, u32 a, u32 b, u32 c, u32 d, u32 e, u32 f, u32 g)
{
    if (L->n >= 16) return;
    L->c[L->n].fn = fn;
    L->c[L->n].v[0] = a; L->c[L->n].v[1] = b; L->c[L->n].v[2] = c; L->c[L->n].v[3] = d;
    L->c[L->n].v[4] = e; L->c[L->n].v[5] = f; L->c[L->n].v[6] = g;
    L->n++;
}
/* C-side hooks */
static void hc_sfx(s32 id, s32 slot, s32 a2, s32 a3) { log_add(&g_logc, ROM_SFX, (u32)id, (u32)slot, (u32)a2, (u32)a3, 0, 0, 0); }
static void hc_hud(s32 a0, f32 a1, s32 a2, s32 a3, s32 s10, s32 s14, s32 s18)
{ log_add(&g_logc, ROM_HUD, (u32)a0, gc_bits_from_f32(a1), (u32)a2, (u32)a3, (u32)s10, (u32)s14, (u32)s18); }
static void hc_fmt(f32 t, u32 d, s32 m) { log_add(&g_logc, ROM_FMT, gc_bits_from_f32(t), d, (u32)m, 0, 0, 0, 0); }
static f32  hc_mget(void) { log_add(&g_logc, ROM_MGET, 0, 0, 0, 0, 0, 0, 0); return gc_f32_from_bits(MUSIC_VOL); }
static void hc_mset(f32 v) { log_add(&g_logc, ROM_MSET, gc_bits_from_f32(v), 0, 0, 0, 0, 0, 0); }

/* ROM-side hooks (O32: an int first arg puts a float second arg in a1) */
static u32 stk(MipsCpu* c, u32 off)
{
    u32 a = ((u32)c->r[29] + off) & 0x1FFFFFFFu;
    return gc_be32(mipsi_mem + a);
}
static int hr_sfx(MipsCpu* c, uint32_t a, void* u) { (void)a; (void)u;
    log_add(&g_logr, ROM_SFX, (u32)c->r[4], (u32)c->r[5], (u32)c->r[6], (u32)c->r[7], 0, 0, 0); return 1; }
static int hr_hud(MipsCpu* c, uint32_t a, void* u) { (void)a; (void)u;
    log_add(&g_logr, ROM_HUD, (u32)c->r[4], (u32)c->r[5], (u32)c->r[6], (u32)c->r[7],
            stk(c, 0x10), stk(c, 0x14), stk(c, 0x18)); return 1; }
static int hr_fmt(MipsCpu* c, uint32_t a, void* u) { (void)a; (void)u;
    log_add(&g_logr, ROM_FMT, c->f[12], (u32)c->r[5], (u32)c->r[6], 0, 0, 0, 0); return 1; }
static int hr_mget(MipsCpu* c, uint32_t a, void* u) { (void)a; (void)u;
    log_add(&g_logr, ROM_MGET, 0, 0, 0, 0, 0, 0, 0); c->f[0] = MUSIC_VOL; return 1; }
static int hr_mset(MipsCpu* c, uint32_t a, void* u) { (void)a; (void)u;
    log_add(&g_logr, ROM_MSET, c->f[12], 0, 0, 0, 0, 0, 0); return 1; }

/* ---- PRNG --------------------------------------------------------------- */
static u32 g_rng;
static u32 rnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static u32 rndn(u32 n) { return rnd() % n; }
static f32 rndf(f32 lo, f32 hi) { return lo + (hi - lo) * (f32)(rnd() & 0xFFFFFF) / 16777216.0f; }

/* ---- state mutation (applied to the base copy in gc_rdram) -------------- */
typedef struct {
    int bf, fin, loop, next, armed, laps, mode, dbg, kind6, locked;
    int total, out, lapsleft;
} PassCase;

static void put_common_random(void)
{
    int s;
    gc_w8(RACE_G_SFX_ENABLE, (u8)rndn(2));
    gc_w8(RACE_G_MUSIC_DONE, (u8)rndn(2));
    gc_w16(RACE_G_NUM_HUMANS, (u16)(1 + rndn(2)));
    gc_wf32(RACE_G_LAP_LENGTH, rndf(1000.0f, 5000.0f));
    gc_wf32(RACE_G_CLOCK, rndf(0.0f, 400.0f));
    for (s = 0; s < 6; s++) {
        u32 r = race_rec(s), j;
        /* integer-valued distances with frequent ties */
        gc_wf32(r + REC_DIST, (f32)(s32)rndn(6) * 250.0f + (rndn(4) ? 0.0f : rndf(0.0f, 0.99f)));
        gc_w8(r + REC_LOCKED, (u8)(rndn(5) == 0 ? 1 : 0));
        gc_w8(r + REC_OUT, (u8)(rndn(6) == 0 ? 1 : 0));
        gc_wf32(r + REC_FINTIME, rndf(100.0f, 300.0f));
        gc_w8(r + REC_PLACE, (u8)rndn(6));
        gc_w8(race_car(s) + CAR_LAPS, (u8)rndn(4));
        gc_w8(RACE_G_LAP_INDEX + (u32)s, (u8)rndn(4));
        for (j = 0; j < 8; j++) gc_wf32(RACE_G_LAP_TIMES + (u32)s * 32u + j * 4u, rndf(20.0f, 90.0f));
        gc_wf32(RACE_G_BEST_LAP + (u32)s * 4u, rndf(20.0f, 120.0f));
        gc_wf32(RACE_G_SPLIT_LAST + (u32)s * 4u, rndf(0.0f, 200.0f));
    }
}

static void put_pass_case(int car_i, const PassCase* p)
{
    u32 car = race_car(car_i), h = RACE_CP_HDR;
    s16 slot = gc_rs16(car + CAR_SLOT);
    gc_w16(h + CPH_LOOP, (u16)p->loop);
    gc_w16(h + CPH_FINISH, (u16)p->fin);
    gc_w16(h + CPH_BEFORE, (u16)p->bf);
    gc_w16(h + CPH_COUNT, 6);
    gc_w16(car + CAR_NEXT_CP, (u16)p->next);
    gc_w16(car + CAR_LAST_CP, (u16)((p->next + 5) % 6));
    gc_w8(car + CAR_LAPARMED, (u8)p->armed);
    gc_w8(car + CAR_LAPS, (u8)p->laps);
    gc_w32(RACE_G_GAME_MODE, (u32)p->mode);
    gc_w32(RACE_G_DEBUG_FLAGS, (gc_r32(RACE_G_DEBUG_FLAGS) & ~8u) | (u32)p->dbg);
    gc_w8(RACE_SLOT_STATUS + (u32)slot * 8u + 7, (u8)(p->kind6 ? 6 : 0));
    gc_w8(race_rec(slot) + REC_LOCKED, (u8)p->locked);
    gc_w8(race_rec(slot) + REC_OUT, (u8)p->out);
    gc_w16(RACE_G_TOTAL_LAPS, (u16)p->total);
    gc_w8(RACE_G_LAPS_LEFT, (u8)p->lapsleft);
    /* the human-finish stores (rec+0x308/0x309/0x311 bit 0/0x30C, car+0x7EA/
     * 0x7EB, car+0x7D4 bit 3) already hold their final values in the base
     * states, so deleting any of them went unseen (mutate_race.py with the
     * gc_w* delete operator, references/race-rules.md): poison them (no rng draw, so
     * the case sequence is unchanged) */
    {
        u32 r = race_rec(slot);
        gc_w8(r + REC_PL_ACTIVE, 0x5A); gc_w8(r + REC_COLLIDABLE, 0xA5);
        gc_w8(r + REC_COLLIDE_COUNT, 0x5A);  gc_wf32(r + REC_COLLIDE_TIME, 1234.5f);
        gc_w8(car + CAR_DONE_A, 0x5A); gc_w8(car + CAR_DONE_B, 0xA5);
        gc_w32(car + CAR_FLAGS, gc_r32(car + CAR_FLAGS) | 8u);
    }
}

/* ---- one differential run ----------------------------------------------- */
static int g_cases, g_fail, g_fault, g_outside;
/* coverage of the result (counted from the C output, which matched the ROM) */
static int g_cov_arm_in_race, g_cov_lap, g_cov_finish, g_cov_split, g_cov_hud, g_cov_sfx, g_cov_music;
static int g_cov_rank_ties;

static void sync_to_rom(void)
{
    u32 p;
    for (p = 0; p < NPAGES; p++)
        if (g_have[p]) memcpy(mipsi_mem + p * PAGE, gc_rdram + p * PAGE, PAGE);
}
static void restore_base(void)
{
    u32 p;
    for (p = 0; p < NPAGES; p++)
        if (g_have[p]) memcpy(gc_rdram + p * PAGE, g_base + p * PAGE, PAGE);
}

static int compare(const char* what, int verbose)
{
    u32 p, i;
    int bad = 0;
    for (p = 0; p < NPAGES; p++) {
        if (g_touch[p] && !g_have[p]) g_outside++;
        if (!g_have[p]) continue;
        if (memcmp(mipsi_mem + p * PAGE, gc_rdram + p * PAGE, PAGE) == 0) continue;
        for (i = 0; i < PAGE; i++) {
            if (mipsi_mem[p * PAGE + i] != gc_rdram[p * PAGE + i]) {
                if (verbose && g_fail < 6)
                    printf("  %s case %d: 0x%08X rom %02x c %02x\n", what, g_cases,
                           0x80000000u | (p * PAGE + i), mipsi_mem[p * PAGE + i], gc_rdram[p * PAGE + i]);
                bad++;
                break;
            }
        }
    }
    if (g_logc.n != g_logr.n || memcmp(g_logc.c, g_logr.c, sizeof(Call) * (size_t)g_logc.n)) {
        if (verbose && g_fail < 6) {
            int k;
            printf("  %s case %d: call log differs (C %d calls, ROM %d)\n", what, g_cases, g_logc.n, g_logr.n);
            for (k = 0; k < g_logc.n || k < g_logr.n; k++)
                printf("    #%d C %08X %08X %08X | ROM %08X %08X %08X\n", k,
                       k < g_logc.n ? g_logc.c[k].fn : 0, k < g_logc.n ? g_logc.c[k].v[0] : 0, k < g_logc.n ? g_logc.c[k].v[1] : 0,
                       k < g_logr.n ? g_logr.c[k].fn : 0, k < g_logr.n ? g_logr.c[k].v[0] : 0, k < g_logr.n ? g_logr.c[k].v[1] : 0);
        }
        bad++;
    }
    return bad;
}

static void run_passed(int car_i, f32 t, int verbose)
{
    MipsCpu cpu;
    u32 car = race_car(car_i);
    u8 armed0 = gc_r8(car + CAR_LAPARMED), laps0 = gc_r8(car + CAR_LAPS);
    s16 slot = gc_rs16(car + CAR_SLOT);
    u8 lock0 = gc_r8(race_rec(slot) + REC_LOCKED);
    int k;
    sync_to_rom();
    g_logc.n = g_logr.n = 0;
    race_passed_checkpoint(n64_map_host(car), t);
    mipsi_init(&cpu);
    cpu.r[4] = (u64)(s64)(s32)car;
    cpu.r[5] = (u64)(s64)(s32)gc_bits_from_f32(t);
    mipsi_cov = g_cov_passed; mipsi_cov_lo = ROM_PASSED; mipsi_cov_n = PASSED_SIZE;
    if (mipsi_call(&cpu, ROM_PASSED, 2000000) != 0) {
        g_fault++;
        if (g_fault <= 3) printf("  ROM fault: %s\n", cpu.fault_msg);
    }
    mipsi_cov = NULL; mipsi_cov_n = 0;
    g_cases++;
    if (compare("passed_checkpoint", verbose)) g_fail++;
    if (armed0 == 0 && gc_r8(car + CAR_LAPARMED) == 1) g_cov_arm_in_race++;
    if (gc_r8(car + CAR_LAPS) != laps0) g_cov_lap++;
    if (lock0 != 1 && gc_r8(race_rec(slot) + REC_LOCKED) == 1) g_cov_finish++;
    for (k = 0; k < g_logc.n; k++) {
        if (g_logc.c[k].fn == ROM_FMT) g_cov_split++;
        if (g_logc.c[k].fn == ROM_HUD) g_cov_hud++;
        if (g_logc.c[k].fn == ROM_SFX) g_cov_sfx++;
        if (g_logc.c[k].fn == ROM_MSET) g_cov_music++;
    }
}

static int g_rank_cases, g_rank_fail;
static void run_rank(int verbose)
{
    MipsCpu cpu;
    int s, t, ties = 0;
    sync_to_rom();
    g_logc.n = g_logr.n = 0;
    for (s = 0; s < 6; s++)
        for (t = s + 1; t < 6; t++)
            if ((s32)gc_rf32(race_rec(s) + REC_DIST) == (s32)gc_rf32(race_rec(t) + REC_DIST)) ties = 1;
    race_rank_update();
    mipsi_init(&cpu);
    mipsi_cov = g_cov_rank; mipsi_cov_lo = ROM_RANK; mipsi_cov_n = RANK_SIZE;
    if (mipsi_call(&cpu, ROM_RANK, 2000000) != 0) {
        g_fault++;
        if (g_fault <= 3) printf("  ROM fault: %s\n", cpu.fault_msg);
    }
    mipsi_cov = NULL; mipsi_cov_n = 0;
    g_rank_cases++;
    g_cases++;
    if (compare("rank_update", verbose)) g_rank_fail++;
    g_cov_rank_ties += ties;
}

/* ---- case sets (deterministic: identical in --make and test mode) -------- */
static void all_cases(int verbose)
{
    int car_i, bf, nx, a, i;
    g_rng = 0x2049C0DEu;

    /* 1. exhaustive arming grid: every car, every arming checkpoint, every
     *    next checkpoint, armed/unarmed; finish line at 0, laps 0, race mode */
    for (car_i = 0; car_i < 6; car_i++)
        for (bf = 0; bf < 6; bf++)
            for (nx = 0; nx < 6; nx++)
                for (a = 0; a < 2; a++) {
                    PassCase p;
                    memset(&p, 0, sizeof p);
                    p.bf = bf; p.fin = 0; p.loop = 0; p.next = nx; p.armed = a; p.laps = 0;
                    p.mode = 0; p.dbg = 0; p.kind6 = car_i == 0; p.locked = 0;
                    p.total = 3; p.out = 0; p.lapsleft = 3;
                    put_pass_case(car_i, &p);
                    run_passed(car_i, rndf(1.0f, 300.0f), verbose);
                    restore_base();
                }

    /* 2. random full-state cases (laps, finish, human/AI, modes, debug bit,
     *    locked/excluded records, laps-left banner, finish placing) */
    for (i = 0; i < 6000; i++) {
        PassCase p;
        static const int modes[4] = {0, 0, 1, 2};
        static const int lockv[4] = {0, 0, 1, 0xFF};
        car_i = (int)rndn(6);
        put_common_random();
        p.bf = (int)rndn(6); p.fin = (int)rndn(6); p.loop = (int)rndn(2);
        p.next = (int)rndn(6); p.armed = (int)rndn(2);
        p.total = 1 + (int)rndn(3); p.laps = (int)rndn((u32)p.total + 1);
        p.mode = modes[rndn(4)]; p.dbg = rndn(5) == 0 ? 8 : 0;
        p.kind6 = rndn(2); p.locked = lockv[rndn(4)]; p.out = rndn(6) == 0;
        p.lapsleft = 1 + (int)rndn(3);
        if (rndn(2)) p.fin = p.next;          /* bias to finish-line crossings */
        put_pass_case(car_i, &p);
        run_passed(car_i, rndf(1.0f, 300.0f), verbose);
        restore_base();
    }

    /* 3. race_rank_update alone: random distances with ties, locked/out cars,
     *    permuted car->slot mapping, 1..6 cars */
    for (i = 0; i < 4000; i++) {
        int perm[6] = {0, 1, 2, 3, 4, 5}, s;
        put_common_random();
        for (s = 5; s > 0; s--) { int j = (int)rndn((u32)s + 1), tmp = perm[s]; perm[s] = perm[j]; perm[j] = tmp; }
        if (rndn(2)) for (s = 0; s < 6; s++) gc_w16(race_car(s) + CAR_SLOT, (u16)perm[s]);
        gc_w8(RACE_G_NUM_CARS, (u8)(1 + rndn(6)));
        gc_w16(RACE_G_TOTAL_LAPS, (u16)(1 + rndn(3)));
        if (rndn(4) == 0) gc_w8(race_rec(rndn(6)) + REC_LOCKED, 0xFF);
        run_rank(verbose);
        restore_base();
    }
}

static void setup_hooks(void)
{
    race_hooks.sfx_play = hc_sfx; race_hooks.hud_message = hc_hud; race_hooks.format_time = hc_fmt;
    race_hooks.music_get = hc_mget; race_hooks.music_set = hc_mset;
    mipsi_clear_hooks();
    mipsi_set_hook(ROM_SFX, hr_sfx, NULL);
    mipsi_set_hook(ROM_HUD, hr_hud, NULL);
    mipsi_set_hook(ROM_FMT, hr_fmt, NULL);
    mipsi_set_hook(ROM_MGET, hr_mget, NULL);
    mipsi_set_hook(ROM_MSET, hr_mset, NULL);
}

int main(int argc, char** argv)
{
    u32 p;
    gc_rdram_init();
    g_base = calloc(1, GC_RDRAM_SIZE);
    mipsi_mem = calloc(1, MIPSI_MEM_SIZE);
    mipsi_touch = g_touch;
    setup_hooks();

    if (argc == 4 && !strcmp(argv[1], "--make")) {
        FILE* f;
        u32 n = 0;
        if (gc_rdram_load_dump(argv[2]) < 0) return 2;
        memcpy(g_base, gc_rdram, GC_RDRAM_SIZE);
        memset(g_have, 1, sizeof g_have);              /* everything present */
        all_cases(0);
        if (g_fail || g_rank_fail || g_fault) {
            printf("make: %d/%d pass cases and %d rank cases differ, %d faults; fixture not written\n",
                   g_fail, g_cases - g_rank_cases, g_rank_fail, g_fault);
            return 1;
        }
        f = fopen(argv[3], "wb");
        if (!f) return 2;
        for (p = 0; p < NPAGES; p++) n += g_touch[p];
        fwrite("RACEORC1", 1, 8, f);
        { u8 b[4]; gc_put_be32(b, n); fwrite(b, 1, 4, f); }
        for (p = 0; p < NPAGES; p++) {
            u8 b[4];
            if (!g_touch[p]) continue;
            gc_put_be32(b, 0x80000000u | (p * PAGE)); fwrite(b, 1, 4, f);
            fwrite(g_base + p * PAGE, 1, PAGE, f);
        }
        fclose(f);
        printf("make: %u pages written to %s (%d cases, all matching)\n", n, argv[3], g_cases);
        return 0;
    }

    {
        const char* fix = argc > 1 ? argv[1] : "fixtures/oracle_base.fix";
        FILE* f = fopen(fix, "rb");
        char magic[8];
        u8 b[4];
        u32 n, i;
        if (!f) { fprintf(stderr, "oracle fixture %s missing\n", fix); return 2; }
        if (fread(magic, 1, 8, f) != 8 || memcmp(magic, "RACEORC1", 8) || fread(b, 1, 4, f) != 4) { fprintf(stderr, "bad oracle fixture\n"); return 2; }
        n = gc_be32(b);
        for (i = 0; i < n; i++) {
            u32 a;
            if (fread(b, 1, 4, f) != 4) return 2;
            a = gc_be32(b) & 0x1FFFFFFFu;
            if (a % PAGE || a >= GC_RDRAM_SIZE || fread(g_base + a, 1, PAGE, f) != PAGE) { fprintf(stderr, "bad page\n"); return 2; }
            g_have[a / PAGE] = 1;
        }
        fclose(f);
        memcpy(gc_rdram, g_base, GC_RDRAM_SIZE);
        printf("oracle: %u RDRAM pages from %s\n", n, fix);
    }
    all_cases(1);
    /* anything the C wrote outside the fixture pages persists (never restored) */
    {
        int stray = 0;
        for (p = 0; p < NPAGES; p++)
            if (!g_have[p] && memcmp(gc_rdram + p * PAGE, g_base + p * PAGE, PAGE)) stray++;
        printf("oracle: race_passed_checkpoint %d cases, %d differ from ROM; race_rank_update %d cases, %d differ; %d ROM faults; %d touches outside fixture; %d stray C pages\n",
               g_cases - g_rank_cases, g_fail, g_rank_cases, g_rank_fail, g_fault, g_outside, stray);
        cover_report("race_passed_checkpoint", ROM_PASSED, PASSED_SIZE, g_cov_passed);
        cover_report("race_rank_update", ROM_RANK, RANK_SIZE, g_cov_rank);
        printf("oracle coverage: in-race arming %d, lap++ %d, finish lock %d, split %d, laps-left banner %d, sfx %d, music fade %d, rank cases with ties %d\n",
               g_cov_arm_in_race, g_cov_lap, g_cov_finish, g_cov_split, g_cov_hud, g_cov_sfx, g_cov_music, g_cov_rank_ties);
        GC_CHECK(g_fault == 0 && g_outside == 0 && stray == 0, "oracle: ROM ran cleanly inside the fixture pages");
        GC_CHECK(g_fail == 0, "race_passed_checkpoint == ROM 0x800D24C8 on every synthetic case (memory + call log)");
        GC_CHECK(g_rank_fail == 0, "race_rank_update == ROM 0x800D1AB0 on every synthetic case");
        GC_CHECK(g_cov_arm_in_race >= 30, "oracle drives the in-race arming write (car+0x7DC 0->1)");
        GC_CHECK(g_cov_lap >= 100 && g_cov_finish >= 20, "oracle drives lap counting and finish placing");
        GC_CHECK(g_cov_split >= 20 && g_cov_hud >= 20 && g_cov_sfx >= 20 && g_cov_music >= 1,
                 "oracle drives the human-only split / laps-left / sfx / music-fade branches");
        GC_CHECK(g_cov_rank_ties >= 500, "oracle rank cases include distance ties");
    }
    return gc_test_summary("race oracle");
}

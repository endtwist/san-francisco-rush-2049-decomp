/* test_input.c — RDRAM-replay validation of gamecore/input (docs/049).
 *
 * Fixture fixtures/input_run2.hifx = de-swapped RDRAM windows for 553
 * consecutive VI frames of a real race (player_race.st) while m64hi injected
 * fixtures/input_run2_script.txt. For each frame pair (f-1 -> f):
 *   1. mirror := windows(f-1); TICK := tick(f)
 *   2. in_pad_read(pads from script value set at frame f-1)  [thread]
 *      check PadState, CUR, EDGE, PREV, CALIB, STICKB, FSTICK, requery counter
 *   3. in_process_inputs()                                    [game]
 *      check G_CUR/EDGE/REPEAT/STICK, ANY_*, LATCH, LAST_INPUT, REPEAT_TS, records
 *   4. in_car_controls()                                      [car mapping]
 *      check car+0x720 steer, +0x728 brake, +0x72C gas, +0x730 gear, +0x731, +0x732
 * Every checked byte must equal the emulator's frame f. */
#include "input.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct { u32 addr, len; } Seg;
typedef struct { u32 nseg, nfr, stride; Seg seg[64]; u32* frame; u8* data; } Fix;

static int fix_load(const char* path, Fix* fx)
{
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    u8* b = malloc((size_t)n);
    if (fread(b, 1, (size_t)n, f) != (size_t)n) { fclose(f); return -1; }
    fclose(f);
    if (memcmp(b, "HIFX", 4)) return -1;
    u32 o = 4;
    fx->nseg = gc_be32(b + o); o += 4;
    fx->stride = 0;
    for (u32 i = 0; i < fx->nseg; i++) {
        fx->seg[i].addr = gc_be32(b + o); fx->seg[i].len = gc_be32(b + o + 4); o += 8;
        fx->stride += fx->seg[i].len;
    }
    fx->nfr = gc_be32(b + o); o += 4;
    fx->frame = malloc(fx->nfr * sizeof(u32));
    fx->data = malloc((size_t)fx->nfr * fx->stride);
    for (u32 k = 0; k < fx->nfr; k++) {
        fx->frame[k] = gc_be32(b + o); o += 4;
        memcpy(fx->data + (size_t)k * fx->stride, b + o, fx->stride); o += fx->stride;
    }
    free(b);
    return 0;
}
static void fix_apply(const Fix* fx, u32 k)
{
    const u8* p = fx->data + (size_t)k * fx->stride;
    for (u32 i = 0; i < fx->nseg; i++) { gc_write(fx->seg[i].addr, p, fx->seg[i].len); p += fx->seg[i].len; }
}
static const u8* fix_ptr(const Fix* fx, u32 k, u32 addr, u32 len)
{
    const u8* p = fx->data + (size_t)k * fx->stride;
    for (u32 i = 0; i < fx->nseg; i++) {
        if (addr >= fx->seg[i].addr && addr + len <= fx->seg[i].addr + fx->seg[i].len)
            return p + (addr - fx->seg[i].addr);
        p += fx->seg[i].len;
    }
    gc_fatal("fixture lacks 0x%08X+%u", addr, len);
}

static int g_fail_frames;
static int cmp(const Fix* fx, u32 k, u32 addr, u32 len, const char* what, u32 frame)
{
    const u8* want = fix_ptr(fx, k, addr, len);
    const u8* got = gc_ptr(addr, len);
    gc_test_checks++;
    if (memcmp(want, got, len) == 0) return 1;
    gc_test_failures++;
    if (gc_test_failures <= 25) {
        fprintf(stderr, "  frame %u %s @0x%08X:\n    want ", frame, what, addr);
        for (u32 i = 0; i < len && i < 32; i++) fprintf(stderr, "%02x", want[i]);
        fprintf(stderr, "\n    got  ");
        for (u32 i = 0; i < len && i < 32; i++) fprintf(stderr, "%02x", got[i]);
        fprintf(stderr, "\n");
    }
    return 0;
}

#define MAXEV 8192
static u32 evf[MAXEV], evv[MAXEV]; static int evp[MAXEV], nev;
static u32 script_value(int port, u32 frame)
{
    u32 v = 0;
    for (int i = 0; i < nev; i++) if (evp[i] == port && evf[i] <= frame) v = evv[i];
    return v;
}

int main(int argc, char** argv)
{
    const char* dir = argc > 1 ? argv[1] : "fixtures";
    char p[1024];
    Fix run, cst;
    snprintf(p, sizeof p, "%s/input_run2.hifx", dir);
    if (fix_load(p, &run)) { printf("SKIP: missing %s\n", p); return 0; }
    snprintf(p, sizeof p, "%s/input_consts.hifx", dir);
    if (fix_load(p, &cst)) { printf("SKIP: missing %s\n", p); return 0; }
    snprintf(p, sizeof p, "%s/input_run2_script.txt", dir);
    FILE* sf = fopen(p, "r");
    if (!sf) { printf("SKIP: missing %s\n", p); return 0; }
    char line[256];
    while (fgets(line, sizeof line, sf) && nev < MAXEV) {
        unsigned f, v; int port;
        if (sscanf(line, "%u %d %x", &f, &port, &v) == 3) { evf[nev] = f; evp[nev] = port; evv[nev] = v; nev++; }
    }
    fclose(sf);

    /* ---- A. ROM constants: compiled tables == RDRAM ground truth ---- */
    gc_rdram_init();
    gc_rdram_clear();
    fix_apply(&cst, 0);
    u8 want[0x4C + 4 + 4 + 0x18];
    gc_read(IN_A_REMAP, want, 0x4C);
    gc_read(IN_A_REPEAT_SEC, want + 0x4C, 4);
    gc_read(IN_A_TICKS_PER_SEC, want + 0x50, 4);
    gc_read(IN_A_STEER_K, want + 0x54, 0x18);
    gc_rdram_clear();
    in_seed_rdram();
    u8 got[sizeof want];
    gc_read(IN_A_REMAP, got, 0x4C);
    gc_read(IN_A_REPEAT_SEC, got + 0x4C, 4);
    gc_read(IN_A_TICKS_PER_SEC, got + 0x50, 4);
    gc_read(IN_A_STEER_K, got + 0x54, 0x18);
    GC_CHECK(memcmp(want, got, sizeof want) == 0, "in_seed_rdram constants == RDRAM (remap, repeat 0.2, 60.0, steer K)");

    /* ---- B. in_stick_normalize spot checks vs observed emulator floats ---- */
    GC_CHECK_U32(gc_bits_from_f32(in_stick_normalize(-48, 1.0f, 71.0f)),
                 gc_bits_from_f32(-48.0f / 71.0f), "normalize(-48,1,71)");
    GC_CHECK_U32(gc_bits_from_f32(in_stick_normalize(-80, 1.0f, 72.0f)), gc_bits_from_f32(-1.0f), "normalize clamp");

    /* ---- C. frame-pair replay ---- */
    int pairs = 0, thread_ok = 0, game_ok = 0, car_ok = 0, external_gear = 0;
    u32 first = 14;                 /* frames 8..10 precede the state load; 11..13 settle */
    for (u32 k = 1; k < run.nfr; k++) {
        u32 f = run.frame[k];
        if (run.frame[k - 1] != f - 1 || f < first) continue;
        pairs++;
        int before = gc_test_failures;
        gc_rdram_clear();
        fix_apply(&run, k - 1);
        fix_apply(&cst, 0);
        /* Observed schedule (docs/049): the input thread runs pad_read on every
         * scheduler tick and the tick advances by 2 per VI frame, so each frame is
         * read(t-1) -> car_controls -> game process_inputs(t-1) -> read(t) -> car_controls.
         * (car_controls 0x800E681C is called from 0x800E6AF8, which the input
         * thread 0x800E7808 runs after every successful pad_read.) */
        u32 t = gc_be32(fix_ptr(&run, k, IN_A_TICK, 4));
        u8 st[4];
        for (u32 i = 0; i < 4; i++) st[i] = *fix_ptr(&run, k, IN_A_CONT_STATUS + i * 4 + 3, 1);
        InContPad pads[4];
        for (int i = 0; i < 4; i++) pads[i] = in_pad_from_m64p(script_value(i, f - 1));
        gc_w32(IN_A_TICK, t - 1);
        in_pad_read(pads, st);
        in_car_controls();
        in_process_inputs();
        gc_w32(IN_A_TICK, t);
        in_pad_read(pads, st);
        in_car_controls();
        cmp(&run, k, IN_A_PAD, 0x40, "PadState[4]", f);
        cmp(&run, k, IN_A_CUR, 16, "CUR", f);
        cmp(&run, k, IN_A_EDGE, 16, "EDGE", f);
        cmp(&run, k, IN_A_PREV, 16, "PREV", f);
        cmp(&run, k, IN_A_CALIB, 8, "CALIB", f);
        cmp(&run, k, IN_A_STICKB, 8, "STICKB", f);
        cmp(&run, k, IN_A_FSTICK, 32, "FSTICK", f);
        cmp(&run, k, IN_A_REQUERY_CNT, 1, "requery counter", f);
        if (gc_test_failures == before) thread_ok++;
        int b2 = gc_test_failures;
        cmp(&run, k, IN_A_LATCH, 16, "LATCH", f);
        cmp(&run, k, IN_A_G_CUR, 16, "G_CUR", f);
        cmp(&run, k, IN_A_G_EDGE, 16, "G_EDGE", f);
        cmp(&run, k, IN_A_G_REPEAT, 16, "G_REPEAT", f);
        cmp(&run, k, IN_A_G_STICK, 32, "G_STICK", f);
        cmp(&run, k, IN_A_ANY_CUR, 4, "ANY_CUR", f);
        cmp(&run, k, IN_A_ANY_EDGE, 4, "ANY_EDGE", f);
        cmp(&run, k, IN_A_ANY_REPEAT, 4, "ANY_REPEAT", f);
        cmp(&run, k, IN_A_LAST_INPUT, 4, "LAST_INPUT", f);
        cmp(&run, k, IN_A_REPEAT_TS, 0x200, "REPEAT_TS", f);
        cmp(&run, k, IN_A_REC, 4 * IN_REC_STRIDE, "PlayerRec[4]", f);
        if (gc_test_failures == b2) game_ok++;
        int b3 = gc_test_failures;
        /* +0x724 is written by the engine model (doc 023), not by this path */
        cmp(&run, k, IN_A_CARS + IN_CAR_STEER, 4, "car0 +0x720 steer", f);
        cmp(&run, k, IN_A_CARS + IN_CAR_BRAKE, 8, "car0 +0x728/+0x72C brake/gas", f);
        cmp(&run, k, IN_A_CARS + IN_CAR_731, 2, "car0 +0x731/+0x732", f);
        {   /* gear byte: also written outside this path (0x800D0F44.., 0x800E56CC..,
             * 0x800E5EB0: respawn / automatic transmission). A mismatch where our
             * walker left the gear unchanged is attributed to those writers. */
            u8 pre = *fix_ptr(&run, k - 1, IN_A_CARS + IN_CAR_GEAR, 1);
            u8 wantg = *fix_ptr(&run, k, IN_A_CARS + IN_CAR_GEAR, 1);
            if (gc_r8(IN_A_CARS + IN_CAR_GEAR) == pre && wantg != pre) {
                external_gear++;
                printf("  note: frame %u gear %d -> %d by a non-input writer (our walker: unchanged)\n",
                       f, (s8)pre, (s8)wantg);
            } else {
                cmp(&run, k, IN_A_CARS + IN_CAR_GEAR, 1, "car0 +0x730 gear", f);
            }
        }
        if (gc_test_failures == b3) car_ok++;
        if (gc_test_failures != before) g_fail_frames++;
    }
    printf("replayed %d frame pairs: thread %d/%d, game %d/%d, car %d/%d exact\n",
           pairs, thread_ok, pairs, game_ok, pairs, car_ok, pairs);
    GC_CHECK(pairs >= 500, "replayed >= 500 frame pairs");
    GC_CHECK(external_gear <= 2, "at most 2 non-input gear writes excluded");
    return gc_test_summary("gamecore/input");
}

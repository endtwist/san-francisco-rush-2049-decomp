/* m64sbs: side-by-side emulator frontend (docs/081). DEVELOPMENT ONLY.
 *
 *   m64sbs ROM SCRIPT|- OUTDIR
 *
 * Headless mupen64plus (private core with tools/sbs/emu/sbshook.c), from power-on, 4 controllers
 * without paks (as the runner's PIF; SBS_PADS overrides, M64COV_PADS syntax), interrupts NOT
 * randomized (cfg RandomizeInterrupt = False): two runs of the same input give the same RDRAM.
 *
 * Time base = the sbs frame n (entries of game_loop 0x800FD464, tools/sbs/sbs_common.h). The pad
 * words the game reads are latched at every game_loop entry:
 *   record (SCRIPT given): the cov10 script language (tools/coverage/emu/m64cov.c: wait, hold,
 *     release, press, waitstate, waitw, auto, phase (ignored), shot (ignored), poke* (refused:
 *     the runner would not see them), quit; @include FILE) runs per VI as in m64cov and sets the
 *     wanted pads; the latched value is written to OUTDIR/input.txt (sbs input log) on change.
 *   or a tools/playable/scripts file ("FIELD BUTTONS [X Y] [HOLD] [PAD]" by VI field; "# fields N" = end)
 *   replay (SCRIPT = "-", SBS_INPUT=FILE): the latched value comes from the input log.
 * Per sbs frame (both modes):
 *   OUTDIR/frames.txt  "n field state frame_counter(0x80142AFC)"
 *   OUTDIR/hash.bin    SbsRec (SBS_MASK=FILE masks expected-different words; default none)
 *   SBS_DUMP=LIST      (e.g. "100,200-202") full 8 MB RDRAM, big-endian -> OUTDIR/d_<n>.bin
 *   SBS_WATCH="LO HI FROM TO"  log every CPU store into [LO,HI) during sbs frames FROM..TO to
 *                      OUTDIR/watch.txt (sbshook.c W lines)
 *   SBS_TRACE=A,B,..   append the words at those addresses to every frames.txt line
 *   SBS_FRAMES=N       stop after sbs frame N (default: script end / 200000 VI)
 *   SBS_CALLS=A,B,..   log every call to those addresses (a0..a3, sp, ra, thread) -> OUT/calls.txt
 *   SBS_OSLOG=FILE     log OS object creation calls + per-thread lowest $sp (gen_expected.py input)
 * env: SBS_DIR (emulator dir, default /tmp/m64-sbs), SBS_GFX=null|glide (default null). */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include "mupen64plus/m64p_common.h"
#include "mupen64plus/m64p_frontend.h"
#include "mupen64plus/m64p_plugin.h"
#include "../sbs_common.h"

typedef m64p_error (*pfn_CoreStartup)(int, const char*, const char*, void*, ptr_DebugCallback, void*, ptr_StateCallback);
typedef m64p_error (*pfn_CoreDoCommand)(m64p_command, int, void*);
typedef m64p_error (*pfn_CoreAttachPlugin)(m64p_plugin_type, m64p_dynlib_handle);
typedef void* (*pfn_DebugMemGetPointer)(int);
typedef m64p_error (*pfn_PluginStartup)(m64p_dynlib_handle, void*, ptr_DebugCallback);

static pfn_CoreDoCommand DoCommand;
static pfn_DebugMemGetPointer MemGetPointer;
static void (*sbs_set_call_cb)(uint32_t, void (*)(uint32_t, uint32_t));
static void (*sbs_watch)(uint32_t, uint32_t, FILE *);
static void (*sbs_set_frame)(uint32_t);
static volatile uint32_t *sbs_vi_count;
static void (*sbs_calllog)(FILE *, const uint32_t *, int);
static void (*sbs_now)(uint32_t *, uint32_t *);
static void (*sbs_stackdump)(FILE *);
static FILE *oslog_f;

static const char *OUT;
static FILE *trace, *fin_log, *frames_log, *hash_f, *watch_f;
static char **lines; static int nlines, pc;
static unsigned wait_left, wait_kind, wait_addr, wait_mask, wait_val, wait_to, release_after, gap_after, press_port;
static unsigned last_state = 0xFFFFFFFF, maxvi = 200000, vi;
static int quitting, replay;
static unsigned want[4];          /* script's pads (mupen layout) */
static unsigned latched[4], latched_set[4];
static uint32_t sbsn;             /* entries of game_loop so far */
static long stop_frames = -1;
static uint8_t *mask;
static const char *dump_list;
static unsigned w_lo, w_hi, w_from, w_to, w_on;

static int pscript; static void pscript_eval(void);
static unsigned char *ram(void) { return MemGetPointer(M64P_DBG_PTR_RDRAM); }
static unsigned rd32(unsigned a) { unsigned char *r = ram(); return r ? *(unsigned *)(r + (a & 0x7FFFFC)) : 0; }
static unsigned bs16(unsigned v) { return ((v & 0xFF) << 8) | ((v >> 8) & 0xFF); }

/* ---- autopilot (m64cov / docs/066) ---- */
static int g_auto[4], g_ahead[4];
static float rdf(const unsigned char *r, unsigned a) { unsigned w = *(const unsigned *)(r + (a & 0x7FFFFC)); float f; memcpy(&f, &w, 4); return f; }
static int rd16s(const unsigned char *r, unsigned a) { unsigned w = *(const unsigned *)(r + (a & 0x7FFFFC)); return (short)((a & 2) ? (w & 0xFFFF) : (w >> 16)); }
static void autopilot(int p)
{
    static float px[4][16], pz[4][16]; static int ph[4], stuck[4], rev[4];
    const unsigned char *r = ram();
    if (!r) return;
    unsigned rec = 0x152818 + 0x3B8 * p;
    float x = rdf(r, rec + 8), z = rdf(r, rec + 0x10);
    unsigned n = (*(const unsigned *)(r + 0x1407F0)) >> 16, pts = (*(const unsigned *)(r + 0x1407F4)) & 0x7FFFFF;
    if (n == 0 || n > 4000 || pts == 0) return;
    unsigned best = 0; float bd = 1e30f;
    for (unsigned i = 0; i < n; i++) {
        float dx = (float)rd16s(r, pts + 6 * i) - x, dz = (float)rd16s(r, pts + 6 * i + 4) - z;
        if (dx * dx + dz * dz < bd) { bd = dx * dx + dz * dz; best = i; }
    }
    unsigned t = (best + (unsigned)g_ahead[p]) % n;
    float tx = (float)rd16s(r, pts + 6 * t) - x, tz = (float)rd16s(r, pts + 6 * t + 4) - z;
    float hx = rdf(r, rec + 0x50 + 24), hz = rdf(r, rec + 0x50 + 32);
    float mx = x - px[p][ph[p]], mz = z - pz[p][ph[p]];
    px[p][ph[p]] = x; pz[p][ph[p]] = z; ph[p] = (ph[p] + 1) & 15;
    if (mx * mx + mz * mz < 16.0f) stuck[p]++; else stuck[p] = 0;
    if (stuck[p] > 45 && !rev[p]) { rev[p] = 50; stuck[p] = 0; }
    float ang = atan2f(hx * tz - hz * tx, hx * tx + hz * tz);
    int st = (int)(ang * 90.0f) * g_auto[p];
    if (st > 80) st = 80; if (st < -80) st = -80;
    if (rev[p]) { rev[p]--; want[p] = 0x0040u | ((unsigned)((-st) & 0xFF) << 16); }
    else want[p] = 0x0080u | ((unsigned)(st & 0xFF) << 16);
}

static void step(unsigned frame)
{
    if (wait_kind) {
        if (wait_kind == 1) { if (--wait_left) return; }
        else if (wait_kind == 2) {
            if (--wait_left) return;
            if (release_after) { want[press_port] = 0; release_after = 0; wait_left = gap_after; if (wait_left) return; }
        } else if (wait_kind == 3) {
            unsigned v = rd32(wait_addr) & wait_mask;
            int ok = (wait_addr == 0x801174B4 && wait_val == 0xFFFFFFFF) ? (v != 0) : (v == wait_val);
            if (!ok) {
                if (--wait_to) return;
                fprintf(trace, "S %u n=%u TIMEOUT line %d: %s", frame, sbsn, pc, lines[pc - 1]);
            } else fprintf(trace, "S %u n=%u ok line %d: %s", frame, sbsn, pc, lines[pc - 1]);
        }
        wait_kind = 0;
    }
    while (pc < nlines) {
        char *l = lines[pc++];
        char cmd[32] = "", a[256] = "", b[64] = "", c[64] = "", d[64] = "";
        if (sscanf(l, "%31s %255s %63s %63s %63s", cmd, a, b, c, d) < 1 || cmd[0] == '#') continue;
        fprintf(trace, "S %u n=%u do %s", frame, sbsn, l);
        if (!strcmp(cmd, "wait")) { wait_left = strtoul(a, 0, 0); if (wait_left) { wait_kind = 1; return; } }
        else if (!strcmp(cmd, "hold")) want[atoi(a) & 3] = strtoul(b, 0, 16);
        else if (!strcmp(cmd, "release")) { if (a[0]) want[atoi(a) & 3] = 0; else want[0] = want[1] = want[2] = want[3] = 0; }
        else if (!strcmp(cmd, "press")) {
            press_port = atoi(a) & 3; want[press_port] = strtoul(b, 0, 16);
            wait_left = c[0] ? strtoul(c, 0, 0) : 4; gap_after = d[0] ? strtoul(d, 0, 0) : 16;
            release_after = 1; wait_kind = 2; return;
        }
        else if (!strcmp(cmd, "waitstate")) {
            wait_kind = 3; wait_addr = 0x801174B4; wait_mask = strtoul(a, 0, 16); wait_val = 0xFFFFFFFF;
            wait_to = b[0] ? strtoul(b, 0, 0) : 3000; return;
        }
        else if (!strcmp(cmd, "waitw")) {
            wait_kind = 3; wait_addr = strtoul(a, 0, 16); wait_mask = strtoul(b, 0, 16); wait_val = strtoul(c, 0, 16);
            wait_to = d[0] ? strtoul(d, 0, 0) : 3000; return;
        }
        else if (!strcmp(cmd, "auto")) { int p = atoi(a) & 3; g_auto[p] = atoi(b); g_ahead[p] = c[0] ? atoi(c) : 10; if (!g_auto[p]) want[p] = 0; }
        else if (!strcmp(cmd, "quit")) { quitting = 1; return; }
        else if (!strcmp(cmd, "phase") || !strcmp(cmd, "shot") || !strcmp(cmd, "dump")) { /* no-op here */ }
        else { fprintf(stderr, "m64sbs: unsupported script command '%s' (poke/save/load would make the runner diverge)\n", cmd); exit(2); }
    }
    if (pc >= nlines) quitting = 1;
}

static void write_dump(const char *path)
{
    unsigned char *r = ram(), *b = malloc(SBS_RAM);
    for (unsigned i = 0; i < SBS_RAM; i += 4) { b[i] = r[i + 3]; b[i + 1] = r[i + 2]; b[i + 2] = r[i + 1]; b[i + 3] = r[i]; }
    FILE *o = fopen(path, "wb"); if (o) { fwrite(b, 1, SBS_RAM, o); fclose(o); }
    free(b);
}

/* time-sync points (docs/081 sec. 3): game_loop entries and the calls of the VI-tick time functions
 * the runner dispatches as ports; OUT/sync.txt "target vi n" in call order. The runner spins its
 * hardware clock to the same VI count at the same point of the same call sequence. */
static const uint32_t sync_targets[] = { 0x800FD464u /* game_loop */, 0x80001350u /* viTickStart */,
                                         0x800014F0u /* viScheduleTick */, 0x8000153Cu /* viDeadlineAdd */,
                                         0x80007270u /* osRecvMesg */, 0x800075E0u /* osSendMesg */,
    /* the game_loop phases (its direct callees): the emulator spends CPU time (= VI fields) between them */
    0x800C9AE0u /* game_mode_handler */, 0x800EDDC0u /* attract_or_transition */, 0x800C997Cu /* process_inputs */,
    0x800CA3B4u /* playgame_state_change */, 0x800FD238u /* input_aux_handler */, 0x800DB81Cu /* RaceStateMachine_Update */,
    0x800FBF88u /* countdown */, 0x800FBC30u /* countdown_handler */, 0x800F733Cu /* UpdateActiveObjects */,
    0x800B0868u /* PhysicsObjectList_Update */, 0x800B811Cu /* Effects_UpdateEmitters */, 0x800A04C4u /* Input_ProcessGameplayPad */,
    /* resource requests and the venue loader (where the game thread hands work to the loader thread) */
    0x80097798u /* resource_request */, 0x800BB9B0u /* race_load_venue */,
    0x800E6AF8u /* race_sim_step: sim thread only, its order against the game thread's points */,
    0x8008ABE4u /* the audio thread's per-frame MusyX work (thread 0x80035260): its order, as the sim's */,
    0x80009854u /* osContGetReadData on the sim thread: its pad read's SI completed (docs/089 D10) */,
    0x8000BE70u /* osAiSetNextBuffer on the AI thread (one per AI interrupt): when the AI interrupts came (docs/089 D7) */ };
static FILE *sync_f;
static void on_game_loop(uint32_t target);
/* message operations sync only on the game thread (OSThread 0x800344E0): where it blocks or hands
 * work to the other threads is where the emulator's time passes between its computations */
static void on_sync(uint32_t target, uint32_t pc)
{
    unsigned thr = rd32(0x8002C3E0);
    /* the loader thread's "loaded" osSendMesg (jal 0x800AC7E0 in its loop 0x800AC75C): own entry kind */
    if (target == 0x800075E0u && pc == 0x800AC7E0u) { if (sync_f) fprintf(sync_f, "800AC7E0 %u %u %08X\n", *sbs_vi_count, sbsn, thr); return; }
    /* message ops: the game thread (0x800344E0) and the loader thread (0x80034690, its osSendMesg =
     * "resource loaded": where the emulator's load time ends) */
    /* every other sync point: the game thread only. Other threads (the main thread's event loop calls
     * attract_or_transition 0x800EDDC0 on a retrace) are woken by hardware events, which the host
     * delivers at the same VI anyway; a busy wait there would starve the loader (docs/081 sec. 3) */
    if (target == 0x800E6AF8u) { if (thr == 0x80034840u && sync_f) fprintf(sync_f, "%08X %u %u %08X\n", target, *sbs_vi_count, sbsn, thr); return; }
    if (target == 0x8008ABE4u) { if (thr == 0x80035260u && sync_f) fprintf(sync_f, "%08X %u %u %08X\n", target, *sbs_vi_count, sbsn, thr); return; }
    if (target == 0x8000BE70u) {   /* "8000BE70 vi n thread togo": togo = COUNT until the next VI interrupt */
        if (thr == 0x80038040u && sync_f && sbs_now) { uint32_t c, nv; sbs_now(&c, &nv); fprintf(sync_f, "%08X %u %u %08X %u\n", target, *sbs_vi_count, sbsn, thr, nv - c); }
        return;
    }
    if (target == 0x80009854u) { if (thr == 0x80034840u && sync_f) fprintf(sync_f, "%08X %u %u %08X\n", target, *sbs_vi_count, sbsn, thr); return; }
    if (thr != 0x800344E0u) return;
    if (sync_f) fprintf(sync_f, "%08X %u %u %08X\n", target, *sbs_vi_count, sbsn, thr);
    if (target == 0x800FD464u) on_game_loop(target);
}

/* the game thread is about to enter game_loop: sbs frame sbsn */
static void on_game_loop(uint32_t target)
{
    (void)target;
    uint32_t n = sbsn;
    if (pscript && !replay) pscript_eval();
    for (int p = 0; p < 4; p++) {
        unsigned v;
        if (replay) { uint16_t b; int8_t x, y; sbs_input_at(n, p, &b, &x, &y); v = bs16(b) | ((unsigned)(uint8_t)x << 16) | ((unsigned)(uint8_t)y << 24); }
        else v = want[p];
        if (!latched_set[p] || v != latched[p]) {
            if (fin_log) fprintf(fin_log, "%u %d %04X %d %d\n", n, p, bs16(v & 0xFFFF), (int8_t)(v >> 16), (int8_t)(v >> 24));
            latched[p] = v; latched_set[p] = 1;
        }
    }
    unsigned st = rd32(0x801174B4);
    if (frames_log) {
        fprintf(frames_log, "%u %u %08X %u", n, *sbs_vi_count, st, rd32(0x80142AFC));
        for (int i = 0; i < sbs_ntrace; i++) fprintf(frames_log, " %08X", rd32(0x80000000u | sbs_trace_a[i]));
        fputc('\n', frames_log);
    }
    if (hash_f) {
        SbsRec rec; rec.magic = SBS_MAGIC; rec.n = n; rec.field = *sbs_vi_count; rec.state = st;
        sbs_hash((const uint32_t *)ram(), 0, mask, rec.blk, n);
        fwrite(&rec, sizeof rec, 1, hash_f);
    }
    if (sbs_in_list(dump_list, n)) { char p[1024]; snprintf(p, sizeof p, "%s/d_%u.bin", OUT, n); write_dump(p); }
    if (watch_f) {
        if (n == w_from) { sbs_watch(w_lo, w_hi, watch_f); w_on = 1; }
        if (w_on) { sbs_set_frame(n); fprintf(watch_f, "F %u\n", n); }
        if (n > w_to && w_on) { sbs_watch(0, 0, NULL); w_on = 0; }
    }
    sbsn = n + 1;
    if (stop_frames >= 0 && (long)n >= stop_frames) quitting = 1;
}

/* every SI read: the value it returns, logged by VI count on change -> OUT/input_vi.txt
 * "VI PAD BUTTONS X Y" (what the runner replays: same value at the same VI field) */
static FILE *fin_vi; static unsigned vi_last[4], vi_set[4];
/* playable-format scripts (tools/playable/scripts: "FIELD BUTTONS_HEX [X Y] [HOLD] [PAD]", N64 button
 * bits, keyed by VI field): evaluated at every game_loop entry with the current VI count, exactly as
 * tools/playable/run.c on_pad (latest step <= field per pad; HOLD fields then released) */
typedef struct { unsigned field, b, hold; int x, y, pad; } PStep;
static PStep psteps[4096]; static int npsteps; static unsigned pscript_end;
static void pscript_eval(void)
{
    unsigned f = *sbs_vi_count;
    for (int p = 0; p < 4; p++) {
        unsigned v = 0;
        for (int i = 0; i < npsteps && psteps[i].field <= f; i++) {
            if (psteps[i].pad != p) continue;
            unsigned b = (psteps[i].hold && f >= psteps[i].field + psteps[i].hold) ? 0 : psteps[i].b;
            v = bs16(b) | ((unsigned)(psteps[i].x & 0xFF) << 16) | ((unsigned)(psteps[i].y & 0xFF) << 24);
        }
        want[p] = v;
    }
    if (pscript_end && f >= pscript_end) quitting = 1;
}

static unsigned in_get(int ch)
{
    unsigned v = latched[ch & 3];
    if (fin_vi && (!vi_set[ch & 3] || vi_last[ch & 3] != v)) {
        fprintf(fin_vi, "%u %d %04X %d %d\n", *sbs_vi_count, ch & 3, bs16(v & 0xFFFF), (int8_t)(v >> 16), (int8_t)(v >> 24));
        vi_last[ch & 3] = v; vi_set[ch & 3] = 1;
    }
    return v;
}

/* mupen's frame callback = one per completed gfx task (rsp_core new_frame), as m64cov: the script's
 * wait/press counts are in gfx frames (cov10 session compatibility); frames.txt has the real VI count */
static void FrameCallback(unsigned frame)
{
    vi = frame;
    unsigned st = rd32(0x801174B4);
    if (st != last_state) { fprintf(trace, "F %u n=%u %08x\n", frame, sbsn, st); last_state = st; }
    if (!replay && !pscript) {
        for (int p = 0; p < 4; p++) if (g_auto[p] && (st & 0x400000)) autopilot(p);
        if (!quitting) step(frame);
    }
    if (quitting || frame >= maxvi) {
        if (quitting != 2) { fprintf(trace, "S %u n=%u END%s\n", frame, sbsn, frame >= maxvi ? " MAXVI" : ""); fflush(NULL); quitting = 2; }
        DoCommand(M64CMD_STOP, 0, NULL);
    }
}

static void DebugCallback(void *ctx, int level, const char *msg) { (void)ctx; if (level <= M64MSG_WARNING) fprintf(stderr, "[m64 %d] %s\n", level, msg); }
static void StateCallback(void *ctx, m64p_core_param p, int v) { (void)ctx; (void)p; (void)v; }
static void *sym(void *h, const char *n) { void *p = dlsym(h, n); if (!p) { fprintf(stderr, "missing %s\n", n); exit(1); } return p; }

static void load_script(const char *path, int depth)
{
    FILE *sf = fopen(path, "r"); if (!sf) { perror(path); exit(1); }
    char buf[512];
    while (fgets(buf, sizeof buf, sf) && nlines < 100000) {
        if (!strncmp(buf, "@include", 8) && depth < 8) {
            char inc[256], full[1024]; sscanf(buf + 8, "%255s", inc);
            const char *sl = strrchr(path, '/');
            if (inc[0] != '/' && sl) snprintf(full, sizeof full, "%.*s/%s", (int)(sl - path), path, inc); else snprintf(full, sizeof full, "%s", inc);
            load_script(full, depth + 1);
            continue;
        }
        lines[nlines++] = strdup(buf);
    }
    fclose(sf);
}

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "usage: m64sbs ROM SCRIPT|- OUTDIR\n"); return 1; }
    OUT = argv[3];
    const char *base = getenv("SBS_DIR") ? getenv("SBS_DIR") : "/tmp/m64-sbs";
    char path[1024];
    lines = malloc(sizeof(char *) * 100000);
    replay = !strcmp(argv[2], "-");
    if (replay) {
        if (!getenv("SBS_INPUT")) { fprintf(stderr, "replay needs SBS_INPUT\n"); return 1; }
        sbs_input_load(getenv("SBS_INPUT"));
    } else load_script(argv[2], 0);
    for (int i = 0; i < nlines; i++) {   /* playable format? ("# fields N" header or numeric steps) */
        unsigned fl, bt, hold = 0; int x = 0, y = 0, pad = 0;
        char *h = strchr(lines[i], '#');
        if (h && sscanf(h, "# fields %u", &fl) == 1) { pscript = 1; pscript_end = fl; continue; }
        if (h) *h = 0;
        int k = sscanf(lines[i], "%u %x %d %d %u %d", &fl, &bt, &x, &y, &hold, &pad);
        if (k >= 2 && npsteps < 4096) { pscript = 1; psteps[npsteps++] = (PStep){ fl, bt, k >= 5 ? hold : 0, x, y, k >= 6 ? (pad & 3) : 0 }; }
    }
    if (pscript) nlines = 0;
    snprintf(path, sizeof path, "%s/trace.log", OUT); trace = fopen(path, "w"); if (!trace) { perror(path); return 1; }
    setvbuf(trace, NULL, _IOLBF, 0);
    snprintf(path, sizeof path, "%s/input.txt", OUT); fin_log = fopen(path, "w");
    fprintf(fin_log, "# sbs input log (tools/sbs/sbs_common.h): N PAD BUTTONS(N64 hex) X Y; %s %s\n", replay ? "replay of" : "recorded from", replay ? getenv("SBS_INPUT") : argv[2]);
    snprintf(path, sizeof path, "%s/frames.txt", OUT); frames_log = fopen(path, "w");
    snprintf(path, sizeof path, "%s/input_vi.txt", OUT); fin_vi = fopen(path, "w");
    fprintf(fin_vi, "# sbs input by VI (docs/081): VI PAD BUTTONS(N64 hex) X Y = the value every SI read from that VI on returned\n");
    snprintf(path, sizeof path, "%s/hash.bin", OUT); hash_f = fopen(path, "wb");
    snprintf(path, sizeof path, "%s/sync.txt", OUT); sync_f = fopen(path, "w");
    mask = sbs_mask_load(getenv("SBS_MASK"), NULL);
    dump_list = getenv("SBS_DUMP");
    sbs_trace_parse(getenv("SBS_TRACE"));
    if (getenv("SBS_FRAMES")) stop_frames = strtol(getenv("SBS_FRAMES"), 0, 0);
    if (getenv("SBS_MAXVI")) maxvi = strtoul(getenv("SBS_MAXVI"), 0, 0);
    if (getenv("SBS_WATCH")) {
        if (sscanf(getenv("SBS_WATCH"), "%x %x %u %u", &w_lo, &w_hi, &w_from, &w_to) != 4) { fprintf(stderr, "SBS_WATCH=\"LO HI FROM TO\"\n"); return 1; }
        snprintf(path, sizeof path, "%s/watch.txt", OUT); watch_f = fopen(path, "w");
    }

    snprintf(path, sizeof path, "%s/core/projects/unix/libmupen64plus.dylib", base);
    void *core = dlopen(path, RTLD_NOW);
    if (!core) { fprintf(stderr, "dlopen core: %s\n", dlerror()); return 1; }
    pfn_CoreStartup Startup = sym(core, "CoreStartup");
    DoCommand = sym(core, "CoreDoCommand");
    pfn_CoreAttachPlugin Attach = sym(core, "CoreAttachPlugin");
    MemGetPointer = sym(core, "DebugMemGetPointer");
    sbs_set_call_cb = sym(core, "sbs_set_call_cb"); sbs_watch = sym(core, "sbs_watch"); sbs_set_frame = sym(core, "sbs_set_frame"); sbs_vi_count = sym(core, "sbs_vi_count");
    sbs_calllog = sym(core, "sbs_calllog"); sbs_now = sym(core, "sbs_now"); sbs_stackdump = sym(core, "sbs_stackdump");
    if (getenv("SBS_CALLS")) {   /* SBS_CALLS="A,B,..": log every call to those addresses -> OUT/calls.txt */
        static uint32_t t[32]; int n = 0; const char *c = getenv("SBS_CALLS");
        while (*c && n < 32) { char *e; t[n++] = (uint32_t)strtoul(c, &e, 16); if (e == c) break; c = *e == ',' ? e + 1 : e; }
        snprintf(path, sizeof path, "%s/calls.txt", OUT); oslog_f = fopen(path, "w"); sbs_calllog(oslog_f, t, n);
    } else if (getenv("SBS_OSLOG")) {   /* OS object creation log for gen_expected.py */
        static const uint32_t t[] = { 0x80006F30u /* osCreateThread */, 0x80006A00u /* osCreateMesgQueue */,
                                      0x80006A30u /* osSetEventMesg */, 0x80006E10u /* osSetEventMesgAlt */ };
        oslog_f = fopen(getenv("SBS_OSLOG"), "w"); sbs_calllog(oslog_f, t, 4);
    }

    FILE *rf = fopen(argv[1], "rb"); if (!rf) { fprintf(stderr, "no ROM %s\n", argv[1]); return 1; }
    fseek(rf, 0, SEEK_END); long rlen = ftell(rf); fseek(rf, 0, SEEK_SET);
    unsigned char *rom = malloc(rlen); if (fread(rom, 1, rlen, rf) != (size_t)rlen) return 1; fclose(rf);
    snprintf(path, sizeof path, "%s/cfg", base);
    if (Startup(0x020000, path, "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus", NULL, DebugCallback, NULL, StateCallback) != M64ERR_SUCCESS) { fprintf(stderr, "startup fail\n"); return 1; }
    if (DoCommand(M64CMD_ROM_OPEN, (int)rlen, rom) != M64ERR_SUCCESS) { fprintf(stderr, "rom open fail\n"); return 1; }

    const char *gfx = getenv("SBS_GFX") ? getenv("SBS_GFX") : "null";
    char gfxp[1024], inp[1024];
    if (!strcmp(gfx, "null")) snprintf(gfxp, sizeof gfxp, "%s/m64nullvideo.dylib", base);
    else snprintf(gfxp, sizeof gfxp, "/opt/homebrew/lib/mupen64plus/mupen64plus-video-glide64mk2.dylib");
    snprintf(inp, sizeof inp, "%s/sbsinput.dylib", base);
    const char *plugins[] = { gfxp, inp, "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-rsp-hle.dylib" };
    m64p_plugin_type types[] = { M64PLUGIN_GFX, M64PLUGIN_INPUT, M64PLUGIN_RSP };
    for (int i = 0; i < 3; i++) {
        void *h = dlopen(plugins[i], RTLD_NOW); if (!h) { fprintf(stderr, "dlopen %s: %s\n", plugins[i], dlerror()); return 1; }
        if (i == 1) {
            unsigned (**get)(int) = sym(h, "sbsin_get"); *get = in_get;
            int *present = sym(h, "sbsin_present"), *pak = sym(h, "sbsin_pak");
            const char *pads = getenv("SBS_PADS");
            for (int p = 0; pads && p < 4 && *pads; p++) {
                present[p] = (*pads == '1');
                const char *k = strchr(pads, ':');
                pak[p] = PLUGIN_NONE;
                if (k && !strncmp(k + 1, "mem", 3)) pak[p] = PLUGIN_MEMPAK;
                else if (k && !strncmp(k + 1, "rumble", 6)) pak[p] = PLUGIN_RUMBLE_PAK;
                const char *nx = strchr(pads, ','); if (!nx) break; pads = nx + 1;
            }
        }
        pfn_PluginStartup ps = (pfn_PluginStartup)dlsym(h, "PluginStartup");
        if (ps && ps(core, NULL, DebugCallback) != M64ERR_SUCCESS) { fprintf(stderr, "plugin startup fail %s\n", plugins[i]); return 1; }
        if (Attach(types[i], h) != M64ERR_SUCCESS) { fprintf(stderr, "attach fail %s\n", plugins[i]); return 1; }
    }
    for (unsigned i = 0; i < sizeof sync_targets / sizeof sync_targets[0]; i++) sbs_set_call_cb(sync_targets[i], on_sync);
    DoCommand(M64CMD_SET_FRAME_CALLBACK, 1, (void *)FrameCallback);
    int lim = 0;
    DoCommand(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &lim);
    m64p_error e = DoCommand(M64CMD_EXECUTE, 0, NULL);
    fprintf(stderr, "execute returned %d, sbs frames %u, vi %u\n", e, sbsn, vi);
    if (oslog_f) { sbs_stackdump(oslog_f); fclose(oslog_f); }
    fflush(NULL);
    ((void (*)(void))sym(core, "CoreShutdown"))();
    return 0;
}

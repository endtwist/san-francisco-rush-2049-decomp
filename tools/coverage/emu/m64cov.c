/* m64cov: headless scripted mupen64plus frontend for the cov10 reach map (docs/079).
 *
 *   m64cov ROM SCRIPT OUTDIR
 *
 * Loads the cov10 core (env M64COV_CORE, default /tmp/m64-cov10/core/projects/unix/
 * libmupen64plus.dylib; built by tools/coverage/emu/build.sh with the call counter of
 * covhook.c) and the covinput plugin, then runs SCRIPT one step per frame callback.
 * Script (one command per line, '#' comments):
 *   wait N                 idle N frames (pads keep their held value)
 *   hold P HEX             set pad P (persists)          release [P]   pad(s) -> 0
 *   press P HEX [N [GAP]]  hold N frames (default 4), release, idle GAP frames (default 16)
 *   waitstate MASK [TO]    wait until (game state 0x801174B4 & MASK) != 0, timeout TO frames (default 3000)
 *   waitw ADDR MASK VAL [TO]  wait until (word(ADDR) & MASK) == VAL
 *   poke ADDR VAL | pokeh ADDR VAL | pokeb ADDR VAL
 *   phase NAME             write counters of the running phase to OUTDIR/<phase>.cov, reset, start NAME
 *   shot NAME              screenshot -> OUTDIR/NAME.raw (640x480 RGB bottom-up; real gfx plugin only)
 *   dump NAME              8 MB RDRAM (word-swapped as mupen keeps it) -> OUTDIR/NAME.rdram
 *   save PATH | load PATH  savestate
 *   pak P none|mem|rumble  hot-plug (batch 12, docs/085): change the pak in controller P while running; the
 *                          core removes the old pak at its next poll and inserts the new one 20 polls later
 *                          (needs the batch-12 covinput: covin_set_pak)
 *   present P 0|1          unplug / plug controller P (covin_set_present)
 *   reset [hard]           RESET button: soft reset (PRE-NMI, then the CPU restarts at the boot vector);
 *                          `reset hard` = power cycle. Counters keep counting into the running phase
 *   auto P SIGN [AHEAD]    closed-loop autopilot for local player P (docs/066 driver of the race lane:
 *                          nearest main-road point of the 0x801407F0 graph, aim AHEAD points on, heading
 *                          from player record 0x80152818+P*0x3B8 basis +0x50, A = gas, B + opposite lock
 *                          when stuck). SIGN -1 is the sign the race lane used; auto P 0 = off.
 *   quit
 * Every step result and every game-state change goes to OUTDIR/trace.log
 * ("F frame state" lines, "S frame step-text result" lines). A timeout is logged as
 * TIMEOUT and the script continues (the reach report flags the session).
 * env: M64COV_GFX=null|glide|rice (default glide), M64COV_PADS="1:mem,1:mem,0:none,0:none"
 * (present:pak per port; pak = none|mem|rumble), M64COV_CFG (config dir), M64COV_FAST=0 to keep
 * the speed limiter, M64COV_MAXFRAMES (safety stop, default 60000).
 * harvest10 (docs/080): when the core also carries tools/harvest/emu/caphook.c and
 * M64COV_CAPTARGETS=FILE is set, function entries listed there are captured (RDRAM + registers)
 * into M64COV_CAPDIR (default OUTDIR/cap); every poke is reported to the capture manifest
 * as a precondition (excluded from comparison by the case feeder). */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include "mupen64plus/m64p_common.h"
#include "mupen64plus/m64p_frontend.h"
#include "mupen64plus/m64p_plugin.h"

typedef m64p_error (*pfn_CoreStartup)(int, const char*, const char*, void*, ptr_DebugCallback, void*, ptr_StateCallback);
typedef m64p_error (*pfn_CoreDoCommand)(m64p_command, int, void*);
typedef m64p_error (*pfn_CoreAttachPlugin)(m64p_plugin_type, m64p_dynlib_handle);
typedef void* (*pfn_DebugMemGetPointer)(int);
typedef m64p_error (*pfn_PluginStartup)(m64p_dynlib_handle, void*, ptr_DebugCallback);

static pfn_CoreDoCommand DoCommand;
static pfn_DebugMemGetPointer MemGetPointer;
static int (*cov_dump)(const char *);
static void (*cov_reset)(void);
/* optional harvest10 capture hooks (absent in the plain cov10 core) */
static int (*cap_init)(const char *, const char *);
static void (*cap_frame)(unsigned), (*cap_phase)(const char *), (*cap_poke)(unsigned, unsigned), (*cap_finish)(void);
static volatile unsigned *pad;
static int (*set_pak)(int, int), (*set_present)(int, int);   /* covinput hot-plug (optional) */
static const char *OUT;
static FILE *trace;
static char **lines; static int nlines, pc;
static unsigned wait_left, wait_kind, wait_addr, wait_mask, wait_val, wait_to, release_after, gap_after, press_port;
static char phase[128] = "boot";
static unsigned last_state = 0xFFFFFFFF, maxframes = 60000;
static int quitting;

static unsigned rd32(unsigned a) { unsigned char *r = MemGetPointer(M64P_DBG_PTR_RDRAM); return r ? *(unsigned *)(r + (a & 0x7FFFFC)) : 0; }

static void dump_phase(void)
{
    char p[1024]; snprintf(p, sizeof p, "%s/%s.cov", OUT, phase);
    cov_dump(p);
    cov_reset();
}


/* ---- autopilot (algorithm and addresses from the race lane's m64race, docs/066) ---- */
static int g_auto[4], g_ahead[4];
static float rdf(const unsigned char *r, unsigned a) { unsigned w = *(const unsigned *)(r + (a & 0x7FFFFC)); float f; memcpy(&f, &w, 4); return f; }
static int rd16s(const unsigned char *r, unsigned a) { unsigned w = *(const unsigned *)(r + (a & 0x7FFFFC)); return (short)((a & 2) ? (w & 0xFFFF) : (w >> 16)); }
static void autopilot(int p)
{
    static float px[4][16], pz[4][16]; static int ph[4], stuck[4], rev[4];
    const unsigned char *r = MemGetPointer(M64P_DBG_PTR_RDRAM);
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
    if (rev[p]) { rev[p]--; pad[p] = 0x0040u | ((unsigned)((-st) & 0xFF) << 16); }
    else pad[p] = 0x0080u | ((unsigned)(st & 0xFF) << 16);
}

static void step(unsigned frame)
{
    /* timed / conditional waits */
    if (wait_kind) {
        if (wait_kind == 1) { if (--wait_left) return; }
        else if (wait_kind == 2) {             /* press: hold then release then gap */
            if (--wait_left) return;
            if (release_after) { pad[press_port] = 0; release_after = 0; wait_left = gap_after; if (wait_left) return; }
        } else if (wait_kind == 3) {
            unsigned v = rd32(wait_addr) & wait_mask;
            int ok = (wait_addr == 0x801174B4 && wait_val == 0xFFFFFFFF) ? (v != 0) : (v == wait_val);
            if (!ok) {
                if (--wait_to) return;
                fprintf(trace, "S %u TIMEOUT line %d: %s\n", frame, pc, lines[pc - 1]);
            } else fprintf(trace, "S %u ok line %d: %s\n", frame, pc, lines[pc - 1]);
        }
        wait_kind = 0;
    }
    while (pc < nlines) {
        char *l = lines[pc++];
        char cmd[32] = "", a[256] = "", b[64] = "", c[64] = "", d[64] = "";
        if (sscanf(l, "%31s %255s %63s %63s %63s", cmd, a, b, c, d) < 1 || cmd[0] == '#') continue;
        fprintf(trace, "S %u do %s", frame, l);
        if (!strcmp(cmd, "wait")) { wait_left = strtoul(a, 0, 0); if (wait_left) { wait_kind = 1; return; } }
        else if (!strcmp(cmd, "hold")) pad[atoi(a) & 3] = strtoul(b, 0, 16);
        else if (!strcmp(cmd, "release")) { if (a[0]) pad[atoi(a) & 3] = 0; else pad[0] = pad[1] = pad[2] = pad[3] = 0; }
        else if (!strcmp(cmd, "press")) {
            press_port = atoi(a) & 3; pad[press_port] = strtoul(b, 0, 16);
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
        else if (!strcmp(cmd, "poke") || !strcmp(cmd, "pokeh") || !strcmp(cmd, "pokeb")) {
            unsigned char *r = MemGetPointer(M64P_DBG_PTR_RDRAM);
            unsigned ad = strtoul(a, 0, 16), v = strtoul(b, 0, 16);
            if (cmd[4] == 0) *(unsigned *)(r + (ad & 0x7FFFFC)) = v;
            else if (cmd[4] == 'h') *(unsigned short *)(r + ((ad & 0x7FFFFE) ^ 2)) = (unsigned short)v;
            else r[(ad & 0x7FFFFF) ^ 3] = (unsigned char)v;
            if (cap_poke) cap_poke(ad, cmd[4] == 0 ? 4 : cmd[4] == 'h' ? 2 : 1);
        }
        else if (!strcmp(cmd, "phase")) { dump_phase(); snprintf(phase, sizeof phase, "%s", a); if (cap_phase) cap_phase(phase); }
        else if (!strcmp(cmd, "shot")) {
            static unsigned char buf[640 * 480 * 4];
            char p[1024]; snprintf(p, sizeof p, "%s/%s.raw", OUT, a);
            if (DoCommand(M64CMD_READ_SCREEN, 1, buf) == M64ERR_SUCCESS) { FILE *o = fopen(p, "wb"); if (o) { fwrite(buf, 1, 640 * 480 * 3, o); fclose(o); } }
        }
        else if (!strcmp(cmd, "dump")) {
            char p[1024]; snprintf(p, sizeof p, "%s/%s.rdram", OUT, a);
            FILE *o = fopen(p, "wb"); if (o) { fwrite(MemGetPointer(M64P_DBG_PTR_RDRAM), 1, 0x800000, o); fclose(o); }
        }
        else if (!strcmp(cmd, "save")) DoCommand(M64CMD_STATE_SAVE, 1, a);
        else if (!strcmp(cmd, "load")) DoCommand(M64CMD_STATE_LOAD, 1, a);
        else if (!strcmp(cmd, "pak")) {
            int t = !strcmp(b, "mem") ? PLUGIN_MEMPAK : !strcmp(b, "rumble") ? PLUGIN_RUMBLE_PAK : PLUGIN_NONE;
            int rc = set_pak ? set_pak(atoi(a) & 3, t) : -2;
            if (rc) fprintf(trace, "S %u FAILED pak (rc %d: covinput without covin_set_pak or not initialised)\n", frame, rc);
        }
        else if (!strcmp(cmd, "present")) {
            int rc = set_present ? set_present(atoi(a) & 3, atoi(b) != 0) : -2;
            if (rc) fprintf(trace, "S %u FAILED present (rc %d)\n", frame, rc);
        }
        else if (!strcmp(cmd, "reset")) {
            m64p_error e = DoCommand(M64CMD_RESET, !strcmp(a, "hard") ? 1 : 0, NULL);
            if (e != M64ERR_SUCCESS) fprintf(trace, "S %u FAILED reset (m64p error %d)\n", frame, e);
        }
        else if (!strcmp(cmd, "auto")) { int p = atoi(a) & 3; g_auto[p] = atoi(b); g_ahead[p] = c[0] ? atoi(c) : 10; if (!g_auto[p]) pad[p] = 0; }
        else if (!strcmp(cmd, "quit")) { quitting = 1; return; }
        else fprintf(trace, "S %u UNKNOWN %s", frame, l);
    }
    if (pc >= nlines) quitting = 1;
}

static void FrameCallback(unsigned frame)
{
    unsigned st = rd32(0x801174B4);
    if (cap_frame) cap_frame(frame);
    if (st != last_state) { fprintf(trace, "F %u %08x\n", frame, st); last_state = st; }
    for (int p = 0; p < 4; p++) if (g_auto[p] && (st & 0x400000)) autopilot(p);
    if (!quitting) step(frame);
    if (quitting || frame >= maxframes) {
        if (quitting != 2) { if (frame >= maxframes) fprintf(trace, "S %u MAXFRAMES\n", frame); dump_phase(); fprintf(trace, "S %u END\n", frame); fflush(trace); if (cap_finish) cap_finish(); quitting = 2; }
        DoCommand(M64CMD_STOP, 0, NULL);
    }
}

static void DebugCallback(void *ctx, int level, const char *msg) { (void)ctx; if (level <= M64MSG_WARNING) fprintf(stderr, "[m64 %d] %s\n", level, msg); }
static void StateCallback(void *ctx, m64p_core_param p, int v) { (void)ctx; (void)p; (void)v; }
static void *sym(void *h, const char *n) { void *p = dlsym(h, n); if (!p) { fprintf(stderr, "missing %s\n", n); exit(1); } return p; }

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "usage: m64cov ROM SCRIPT OUTDIR\n"); return 1; }
    OUT = argv[3];
    const char *base = getenv("M64COV_DIR") ? getenv("M64COV_DIR") : "/tmp/m64-cov10";
    char path[1024];
    /* script */
    FILE *sf = fopen(argv[2], "r"); if (!sf) { perror(argv[2]); return 1; }
    char buf[512]; lines = malloc(sizeof(char *) * 100000);
    while (fgets(buf, sizeof buf, sf) && nlines < 100000) lines[nlines++] = strdup(buf);
    fclose(sf);
    snprintf(path, sizeof path, "%s/trace.log", OUT); trace = fopen(path, "w"); if (!trace) { perror(path); return 1; }
    setvbuf(trace, NULL, _IOLBF, 0);
    if (getenv("M64COV_MAXFRAMES")) maxframes = strtoul(getenv("M64COV_MAXFRAMES"), 0, 0);

    snprintf(path, sizeof path, "%s/core/projects/unix/libmupen64plus.dylib", base);
    void *core = dlopen(getenv("M64COV_CORE") ? getenv("M64COV_CORE") : path, RTLD_NOW);
    if (!core) { fprintf(stderr, "dlopen core: %s\n", dlerror()); return 1; }
    pfn_CoreStartup Startup = sym(core, "CoreStartup");
    DoCommand = sym(core, "CoreDoCommand");
    pfn_CoreAttachPlugin Attach = sym(core, "CoreAttachPlugin");
    MemGetPointer = sym(core, "DebugMemGetPointer");
    cov_dump = sym(core, "cov_dump"); cov_reset = sym(core, "cov_reset");
    if (getenv("M64COV_CAPTARGETS") && (cap_init = dlsym(core, "cap_init"))) {
        cap_frame = dlsym(core, "cap_frame"); cap_phase = dlsym(core, "cap_phase");
        cap_poke = dlsym(core, "cap_poke"); cap_finish = dlsym(core, "cap_finish");
        char cd[1024]; snprintf(cd, sizeof cd, "%s/cap", OUT);
        const char *capdir = getenv("M64COV_CAPDIR") ? getenv("M64COV_CAPDIR") : cd;
        char mk[1100]; snprintf(mk, sizeof mk, "mkdir -p '%s'", capdir); if (system(mk)) {}
        int n = cap_init(getenv("M64COV_CAPTARGETS"), capdir);
        fprintf(trace, "S 0 CAPTARGETS %d -> %s\n", n, capdir);
        if (n < 0) { fprintf(stderr, "cap_init: cannot read %s\n", getenv("M64COV_CAPTARGETS")); return 1; }
    } else if (getenv("M64COV_CAPTARGETS")) { fprintf(stderr, "M64COV_CAPTARGETS set but the core has no cap_init (build tools/harvest/emu/build.sh)\n"); return 1; }

    FILE *rf = fopen(argv[1], "rb"); if (!rf) { fprintf(stderr, "no ROM %s\n", argv[1]); return 1; }
    fseek(rf, 0, SEEK_END); long rlen = ftell(rf); fseek(rf, 0, SEEK_SET);
    unsigned char *rom = malloc(rlen); if (fread(rom, 1, rlen, rf) != (size_t)rlen) return 1; fclose(rf);
    snprintf(path, sizeof path, "%s/cfg", base);
    const char *cfg = getenv("M64COV_CFG") ? getenv("M64COV_CFG") : path;
    if (Startup(0x020000, cfg, "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus", NULL, DebugCallback, NULL, StateCallback) != M64ERR_SUCCESS) { fprintf(stderr, "startup fail\n"); return 1; }
    if (DoCommand(M64CMD_ROM_OPEN, (int)rlen, rom) != M64ERR_SUCCESS) { fprintf(stderr, "rom open fail\n"); return 1; }

    const char *gfx = getenv("M64COV_GFX") ? getenv("M64COV_GFX") : "glide";
    char gfxp[1024], inp[1024];
    if (!strcmp(gfx, "null")) snprintf(gfxp, sizeof gfxp, "%s/m64nullvideo.dylib", base);
    else if (!strcmp(gfx, "rice")) snprintf(gfxp, sizeof gfxp, "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-video-rice.dylib");
    else snprintf(gfxp, sizeof gfxp, "/opt/homebrew/lib/mupen64plus/mupen64plus-video-glide64mk2.dylib");
    snprintf(inp, sizeof inp, "%s/covinput.dylib", base);
    const char *plugins[] = { gfxp, inp, "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-rsp-hle.dylib" };
    m64p_plugin_type types[] = { M64PLUGIN_GFX, M64PLUGIN_INPUT, M64PLUGIN_RSP };
    for (int i = 0; i < 3; i++) {
        void *h = dlopen(plugins[i], RTLD_NOW); if (!h) { fprintf(stderr, "dlopen %s: %s\n", plugins[i], dlerror()); return 1; }
        if (i == 1) {
            pad = sym(h, "covin_pad");
            set_pak = dlsym(h, "covin_set_pak"); set_present = dlsym(h, "covin_set_present");
            int *present = sym(h, "covin_present"), *pak = sym(h, "covin_pak");
            const char *pads = getenv("M64COV_PADS") ? getenv("M64COV_PADS") : "1:mem,0:none,0:none,0:none";
            for (int p = 0; p < 4 && *pads; p++) {
                present[p] = (*pads == '1');
                const char *k = strchr(pads, ':');
                pak[p] = PLUGIN_NONE;
                if (k && !strncmp(k + 1, "mem", 3)) pak[p] = PLUGIN_MEMPAK;
                else if (k && !strncmp(k + 1, "rumble", 6)) pak[p] = PLUGIN_RUMBLE_PAK;
                const char *n = strchr(pads, ','); if (!n) break; pads = n + 1;
            }
        }
        pfn_PluginStartup ps = (pfn_PluginStartup)dlsym(h, "PluginStartup");
        if (ps && ps(core, NULL, DebugCallback) != M64ERR_SUCCESS) { fprintf(stderr, "plugin startup fail %s\n", plugins[i]); return 1; }
        if (Attach(types[i], h) != M64ERR_SUCCESS) { fprintf(stderr, "attach fail %s\n", plugins[i]); return 1; }
    }
    DoCommand(M64CMD_SET_FRAME_CALLBACK, 1, (void *)FrameCallback);
    int lim = (getenv("M64COV_FAST") && !strcmp(getenv("M64COV_FAST"), "0")) ? 1 : 0;
    DoCommand(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &lim);
    cov_reset();
    m64p_error e = DoCommand(M64CMD_EXECUTE, 0, NULL);
    fprintf(stderr, "execute returned %d\n", e);
    fclose(trace);
    ((void (*)(void))sym(core, "CoreShutdown"))();
    return 0;
}

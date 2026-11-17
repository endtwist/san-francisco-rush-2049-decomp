/* coverage/1/tools/emu/cov1cap.c — capture REAL function-entry contexts for the
 * coverage/1 copy (read-only source: tools/port2/musyx/emu/w2cap.c, wave-2 agent); home /tmp/m64-cov1/dbg.
 * wave-2 ui oracle with a debugger-enabled mupen64plus core (pure interpreter).
 *
 *   w2cap ROM TARGETS OUTDIR MAXFRAMES     (env COV1_INPUT_SCRIPT = input script)
 * TARGETS lines: "ADDR NAME MAXCAP SKIP EVERY [e]" — breakpoint at ADDR (function
 * entry); hits SKIP+1, SKIP+1+EVERY, ... (up to MAXCAP) write (with `e`: only
 * activations that change RDRAM outside the stack before returning are kept)
 *   OUTDIR/NAME_<k>.bin.gz  8 MB RDRAM at entry (big-endian, de-swapped)
 *   OUTDIR/NAME_<k>.regs    "r<i> <hex64>" x32, "f<i> <hex32>" x32, hi, lo, pc, frame
 * The oracle (game/tests/oracle_musyx/rt/oracle_w2.c `entry` lines) restores
 * both and runs REF (ROM) and CAND (C) from that exact state.
 * Everything lives in /tmp/m64-cov1/dbg (core copy, config, plugin, captures). */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <zlib.h>
#include "m64p_common.h"
#include "m64p_frontend.h"
#include "m64p_plugin.h"
#include "m64p_debugger.h"

#define HOME "/tmp/m64-cov1/dbg"
typedef m64p_error (*pfn_CoreStartup)(int, const char*, const char*, void*, ptr_DebugCallback, void*, ptr_StateCallback);
static m64p_error (*DoCommand)(m64p_command, int, void*);
static void *(*MemGetPointer)(int);
static void *(*GetCPUDataPtr)(m64p_dbg_cpu_data);
static int (*BkpCmd)(m64p_dbg_bkp_command, unsigned int, m64p_breakpoint *);
static m64p_error (*SetRunState)(m64p_dbg_runstate);
static m64p_error (*Step)(void);
static unsigned g_frame, g_maxframes;
static unsigned (*g_polls)(void);
static const char *g_out;
#define MAXT 400
static struct { uint32_t addr; char name[64]; int max, skip, every, hits, caps, effect, tries; } T[MAXT];
/* effect mode: snapshot RDRAM + registers at entry, breakpoint on the return address,
 * keep the capture only if RDRAM outside the current stack changed (the context then
 * exercises more than an early-out). One function tracked at a time. */
static int g_track = -1;
static uint32_t g_ret, g_sp;
static uint8_t g_snap[0x800000];
static int64_t g_sr[32]; static uint32_t g_sf[32]; static int64_t g_shi, g_slo; static unsigned g_sframe;
static int NT;

static void DebugCallback(void *c, int level, const char *msg) { (void)c; if (level <= M64MSG_WARNING) fprintf(stderr, "[m64 %d] %s\n", level, msg); }
static void StateCallback(void *c, m64p_core_param p, int v) { (void)c; (void)p; (void)v; }

static void snap_now(void)
{
    uint32_t *rd = (uint32_t *)MemGetPointer(M64P_DBG_PTR_RDRAM);
    for (int i = 0; i < 0x200000; i++) { uint32_t w = rd[i];
        g_snap[4*i] = w >> 24; g_snap[4*i+1] = w >> 16; g_snap[4*i+2] = w >> 8; g_snap[4*i+3] = w; }
    int64_t *r = (int64_t *)GetCPUDataPtr(M64P_CPU_REG_REG);
    float **fs = (float **)GetCPUDataPtr(M64P_CPU_REG_COP1_SIMPLE_PTR);
    memcpy(g_sr, r, sizeof g_sr);
    for (int i = 0; i < 32; i++) memcpy(&g_sf[i], fs[i], 4);
    g_shi = *(int64_t *)GetCPUDataPtr(M64P_CPU_REG_HI); g_slo = *(int64_t *)GetCPUDataPtr(M64P_CPU_REG_LO);
    g_sframe = g_frame;
}
static long changed_outside_stack(uint32_t sp)
{
    uint32_t *rd = (uint32_t *)MemGetPointer(M64P_DBG_PTR_RDRAM);
    uint32_t lo = (sp & 0x7FFFFF) > 0x10000 ? (sp & 0x7FFFFF) - 0x10000 : 0, hi = (sp & 0x7FFFFF) + 0x100;
    long n = 0;
    for (uint32_t i = 0; i < 0x200000; i++) {
        uint32_t a = 4 * i, w = rd[i];
        if (a >= lo && a < hi) continue;
        if (g_snap[a] != (uint8_t)(w >> 24) || g_snap[a+1] != (uint8_t)(w >> 16) ||
            g_snap[a+2] != (uint8_t)(w >> 8) || g_snap[a+3] != (uint8_t)w) n++;
    }
    return n;
}
static void capture(int t, uint32_t pc)
{
    char p[512];
    const uint8_t *buf = g_snap;
    snprintf(p, sizeof p, "%s/%s_%d.bin.gz", g_out, T[t].name, T[t].caps);
    gzFile g = gzopen(p, "wb6"); gzwrite(g, buf, sizeof g_snap); gzclose(g);
    snprintf(p, sizeof p, "%s/%s_%d.regs", g_out, T[t].name, T[t].caps);
    FILE *f = fopen(p, "w");
    for (int i = 0; i < 32; i++) fprintf(f, "r%d %016llx\n", i, (unsigned long long)g_sr[i]);
    for (int i = 0; i < 32; i++) fprintf(f, "f%d %08x\n", i, g_sf[i]);
    fprintf(f, "hi %016llx\nlo %016llx\npc %08x\nframe %u\n", (unsigned long long)g_shi, (unsigned long long)g_slo, pc, g_sframe);
    fclose(f);
    T[t].caps++;
    fprintf(stderr, "[cov1cap] %s #%d at frame %u poll %u (hit %d)%s\n", T[t].name, T[t].caps, g_sframe, g_polls ? g_polls() : 0, T[t].hits,
            T[t].effect ? " [effectful]" : "");
}

/* framebuffer screenshot (VI origin/width, RGBA5551) -> PNG, for steering the menu scripts */
static void put32(FILE *f, uint32_t v) { uint8_t b[4] = { v >> 24, v >> 16, v >> 8, v }; fwrite(b, 1, 4, f); }
static void chunk(FILE *f, const char *t, const uint8_t *d, uint32_t n)
{
    put32(f, n); uint8_t tb[4]; memcpy(tb, t, 4); fwrite(tb, 1, 4, f); if (n) fwrite(d, 1, n, f);
    uLong c = crc32(0, tb, 4); c = crc32(c, d, n); put32(f, (uint32_t)c);
}
static void shot(unsigned frame)
{
    uint32_t *vi = (uint32_t *)MemGetPointer(M64P_DBG_PTR_VI_REG);
    uint32_t *rd = (uint32_t *)MemGetPointer(M64P_DBG_PTR_RDRAM);
    if (!vi || !rd) return;
    uint32_t origin = vi[1] & 0x7FFFFF, w = vi[2] & 0xFFF, h = 240;
    if (w < 64 || w > 1024) w = 320;
    static uint8_t raw[1024 * 3 * 240 + 240], z[1024 * 3 * 240 * 2];
    uint8_t *o = raw;
    for (uint32_t y = 0; y < h; y++) {
        *o++ = 0;
        for (uint32_t x = 0; x < w; x++) {
            uint32_t a = origin + 2 * (y * w + x);
            uint32_t word = rd[(a & 0x7FFFFC) >> 2];
            uint16_t px = (a & 2) ? (uint16_t)word : (uint16_t)(word >> 16);
            *o++ = ((px >> 11) & 31) * 255 / 31; *o++ = ((px >> 6) & 31) * 255 / 31; *o++ = ((px >> 1) & 31) * 255 / 31;
        }
    }
    uLongf zn = sizeof z; compress(z, &zn, raw, (uLong)(o - raw));
    char p[512]; snprintf(p, sizeof p, "%s/shot_%05u.png", g_out, frame);
    FILE *f = fopen(p, "wb"); if (!f) return;
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    uint8_t ih[13]; uint32_t W = w, H = h;
    ih[0] = W >> 24; ih[1] = W >> 16; ih[2] = W >> 8; ih[3] = W; ih[4] = H >> 24; ih[5] = H >> 16; ih[6] = H >> 8; ih[7] = H;
    ih[8] = 8; ih[9] = 2; ih[10] = 0; ih[11] = 0; ih[12] = 0;
    chunk(f, "IHDR", ih, 13); chunk(f, "IDAT", z, (uint32_t)zn); chunk(f, "IEND", NULL, 0);
    fclose(f);
}

static void dbg_init(void)
{
    for (int i = 0; i < NT; i++) {
        m64p_breakpoint b; memset(&b, 0, sizeof b);
        b.address = T[i].addr; b.endaddr = T[i].addr; b.flags = M64P_BKP_FLAG_ENABLED | M64P_BKP_FLAG_EXEC;
        BkpCmd(M64P_BKP_CMD_ADD_STRUCT, 0, &b);
    }
}
static void dbg_update(unsigned int pc)
{
    if (g_track >= 0 && pc == g_ret) {
        int64_t *r = (int64_t *)GetCPUDataPtr(M64P_CPU_REG_REG);
        if ((uint32_t)r[29] == g_sp) {          /* this activation returned */
            int t = g_track;
            g_track = -1;
            BkpCmd(M64P_BKP_CMD_REMOVE_ADDR, g_ret, NULL);
            if (changed_outside_stack(g_sp) > 0) capture(t, T[t].addr);
        }
    }
    for (int i = 0; i < NT; i++) {
        if (T[i].addr != pc) continue;
        T[i].hits++;
        if (T[i].caps >= T[i].max) continue;
        if (T[i].hits > T[i].skip && (T[i].hits - T[i].skip - 1) % T[i].every == 0) {
            if (!T[i].effect) { snap_now(); capture(i, pc); }
            else if (g_track < 0 && T[i].tries < 2000) {
                int64_t *r = (int64_t *)GetCPUDataPtr(M64P_CPU_REG_REG);
                snap_now();
                g_track = i; g_ret = (uint32_t)r[31]; g_sp = (uint32_t)r[29]; T[i].tries++;
                m64p_breakpoint b; memset(&b, 0, sizeof b);
                b.address = g_ret; b.endaddr = g_ret; b.flags = M64P_BKP_FLAG_ENABLED | M64P_BKP_FLAG_EXEC;
                BkpCmd(M64P_BKP_CMD_ADD_STRUCT, 0, &b);
            }
        }
        /* keep the breakpoint (hit counts stay informative); COV1_REMOVE_DONE=1 removes it */
        if (T[i].caps >= T[i].max && getenv("COV1_REMOVE_DONE")) BkpCmd(M64P_BKP_CMD_REMOVE_ADDR, T[i].addr, NULL);
    }
    SetRunState(M64P_DBG_RUNSTATE_RUNNING);
    Step();
}
static void dbg_vi(void) {}
/* coverage/1 addition: COV1_FRAME_SCRIPT lines "<frame> load PATH | btn HEX | poke8 ADDR:VAL | quit"
 * (frame-ordered; btn overrides the poll-script input from that frame on, btn -1 releases) */
static struct { unsigned f; char op[8]; char arg[400]; } FS[1024]; static int NFS, FSK;
static volatile int *g_btn;
static void frame_script(unsigned frame)
{
    while (FSK < NFS && FS[FSK].f <= frame) {
        const char *op = FS[FSK].op, *arg = FS[FSK].arg;
        if (!strcmp(op, "load")) { int r = DoCommand(M64CMD_STATE_LOAD, 0, (void *)arg); fprintf(stderr, "[cov1cap] frame %u load %s rc=%d\n", frame, arg, r); }
        else if (!strcmp(op, "btn") && g_btn) *g_btn = (int)strtol(arg, 0, 16);
        else if (!strcmp(op, "poke8")) { unsigned a, v; uint32_t *rd = (uint32_t *)MemGetPointer(M64P_DBG_PTR_RDRAM);
            if (sscanf(arg, "%x:%x", &a, &v) == 2 && rd) { uint8_t *b = (uint8_t *)rd; a &= 0x7FFFFF; b[(a & ~3u) | (3 - (a & 3))] = (uint8_t)v; } }
        else if (!strcmp(op, "quit")) DoCommand(M64CMD_STOP, 0, NULL);
        FSK++;
    }
}
static void FrameCallback(unsigned frame)
{
    g_frame = frame;
    frame_script(frame);
    if ((frame % 600) == 0) {
        fprintf(stderr, "[cov1cap] frame %u polls %u:", frame, g_polls ? g_polls() : 0);
        for (int i = 0; i < NT; i++) if (T[i].hits) fprintf(stderr, " %s=%d/%d", T[i].name, T[i].hits, T[i].caps);
        fprintf(stderr, "\n");
    }
    { const char *sh = getenv("COV1_SHOT_EVERY"); if (sh && atoi(sh) > 0 && frame % (unsigned)atoi(sh) == 0) shot(frame); }
    if (g_maxframes && frame >= g_maxframes) DoCommand(M64CMD_STOP, 0, NULL);
}
static void *sym(void *h, const char *n) { void *p = dlsym(h, n); if (!p) { fprintf(stderr, "missing %s\n", n); exit(1); } return p; }

int main(int argc, char **argv)
{
    if (argc < 5) { fprintf(stderr, "usage: w2cap ROM TARGETS OUTDIR MAXFRAMES\n"); return 1; }
    g_out = argv[3]; g_maxframes = (unsigned)strtoul(argv[4], 0, 0);
    FILE *tf = fopen(argv[2], "r"); char line[256];
    while (tf && fgets(line, sizeof line, tf) && NT < MAXT) {
        if (line[0] == '#') continue;
        unsigned a; char n[64], md[8] = ""; int mx = 4, sk = 0, ev = 1;
        if (sscanf(line, "%x %63s %d %d %d %7s", &a, n, &mx, &sk, &ev, md) >= 2) {
            T[NT].addr = a; snprintf(T[NT].name, 64, "%s", n); T[NT].max = mx; T[NT].skip = sk; T[NT].every = ev < 1 ? 1 : ev;
            T[NT].effect = md[0] == 'e'; NT++; }
    }
    if (tf) fclose(tf);
    { const char *fp = getenv("COV1_FRAME_SCRIPT"); FILE *ff = fp ? fopen(fp, "r") : NULL; char l2[512];
      while (ff && fgets(l2, sizeof l2, ff) && NFS < 1024) {
          if (l2[0] == '#') continue;
          FS[NFS].arg[0] = 0;
          if (sscanf(l2, "%u %7s %399[^\n]", &FS[NFS].f, FS[NFS].op, FS[NFS].arg) >= 2) NFS++; }
      if (ff) fclose(ff); }
    void *core = dlopen(HOME "/libmupen64plus.dylib", RTLD_NOW);
    if (!core) { fprintf(stderr, "dlopen core: %s\n", dlerror()); return 1; }
    pfn_CoreStartup Startup = (pfn_CoreStartup)sym(core, "CoreStartup");
    DoCommand = sym(core, "CoreDoCommand");
    m64p_error (*Attach)(m64p_plugin_type, m64p_dynlib_handle) = sym(core, "CoreAttachPlugin");
    MemGetPointer = sym(core, "DebugMemGetPointer");
    GetCPUDataPtr = sym(core, "DebugGetCPUDataPtr");
    BkpCmd = sym(core, "DebugBreakpointCommand");
    SetRunState = sym(core, "DebugSetRunState");
    Step = sym(core, "DebugStep");
    m64p_error (*SetCallbacks)(void (*)(void), void (*)(unsigned int), void (*)(void)) = sym(core, "DebugSetCallbacks");
    FILE *rf = fopen(argv[1], "rb"); if (!rf) { fprintf(stderr, "ROM\n"); return 1; }
    fseek(rf, 0, SEEK_END); long n = ftell(rf); fseek(rf, 0, SEEK_SET);
    unsigned char *rom = malloc(n); if (fread(rom, 1, n, rf) != (size_t)n) return 1; fclose(rf);
    if (Startup(0x020000, HOME "/cfg", "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus", NULL, DebugCallback, NULL, StateCallback)) return 1;
    SetCallbacks(dbg_init, dbg_update, dbg_vi);
    if (DoCommand(M64CMD_ROM_OPEN, (int)n, rom)) { fprintf(stderr, "ROM_OPEN\n"); return 1; }
    const char *plugins[] = { HOME "/w2nullvideo.dylib", HOME "/w2input.dylib",
        "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-rsp-hle.dylib" };
    m64p_plugin_type types[] = { M64PLUGIN_GFX, M64PLUGIN_INPUT, M64PLUGIN_RSP };
    for (int i = 0; i < 3; i++) {
        void *h = dlopen(plugins[i], RTLD_NOW);
        if (!h) { fprintf(stderr, "dlopen %s: %s\n", plugins[i], dlerror()); return 1; }
        m64p_error (*ps)(m64p_dynlib_handle, void *, ptr_DebugCallback) = dlsym(h, "PluginStartup");
        if (ps && ps(core, NULL, DebugCallback)) { fprintf(stderr, "PluginStartup %s\n", plugins[i]); return 1; }
        if (Attach(types[i], h)) { fprintf(stderr, "attach %s\n", plugins[i]); return 1; }
        if (types[i] == M64PLUGIN_INPUT) { g_polls = dlsym(h, "w2_polls"); g_btn = dlsym(h, "cov1_btn"); }
    }
    DoCommand(M64CMD_SET_FRAME_CALLBACK, 1, (void *)FrameCallback);
    int zero = 0;
    DoCommand(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &zero);
    m64p_error e = DoCommand(M64CMD_EXECUTE, 0, NULL);
    fprintf(stderr, "[cov1cap] execute returned %d after %u frames\n", e, g_frame);
    for (int i = 0; i < NT; i++) fprintf(stderr, "[cov1cap] %-26s hits %d captures %d\n", T[i].name, T[i].hits, T[i].caps);
    return 0;
}

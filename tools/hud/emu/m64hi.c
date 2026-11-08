/* m64hi: headless mupen64plus driver for the hud/input workstream (private copy of
 * /tmp/m64ctl/m64ctl.c; all paths under /tmp/m64-hudinput, never /tmp/m64ctl).
 * Deterministic, frame-scripted input: script lines "<frame> <port> <hex m64p BUTTONS value>"
 * (value applies from that VI frame on; bits 0-15 buttons, 16-23 stick X, 24-31 stick Y).
 * Env: HI_LOAD=<state> HI_LOAD_AT=<frame>  HI_DUMP_FROM/HI_DUMP_TO (per-frame window dumps)
 *      HI_FULL=<f1,f2,..> (full 8MB RDRAM dumps)  HI_QUIT_AT=<frame>  HI_SHOT=<f1,..> (needs vis build)
 * Output: <outdir>/w_<frame>.bin = concatenated RAW (word-swapped) windows, layout in WINDOWS[].
 */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mupen64plus/m64p_common.h"
#include "mupen64plus/m64p_frontend.h"
#include "mupen64plus/m64p_plugin.h"
#include "mupen64plus/m64p_debugger.h"
#include <stdint.h>

typedef m64p_error (*pfn_CoreStartup)(int, const char*, const char*, void*, ptr_DebugCallback, void*, ptr_StateCallback);
typedef m64p_error (*pfn_CoreDoCommand)(m64p_command, int, void*);
typedef m64p_error (*pfn_CoreAttachPlugin)(m64p_plugin_type, m64p_dynlib_handle);
typedef void* (*pfn_DebugMemGetPointer)(int);
typedef m64p_error (*pfn_PluginStartup)(m64p_dynlib_handle, void*, ptr_DebugCallback);

static pfn_CoreDoCommand DoCommand;
static pfn_DebugMemGetPointer MemGetPointer;
static void (*hi_set)(int, unsigned);
static unsigned g_n = 0;
static const char *g_out;
static int load_at = -1, dump_from = -1, dump_to = -1, quit_at = -1;
static const char *load_path;
static char full_list[1024], shot_list[1024];
#define MAXS 4096
static struct { unsigned f; int port; unsigned v; } S[MAXS];
static int nS = 0;
/* exec-breakpoint tracer (needs a core built with DBG, e.g. HI_CORE=/tmp/m64core-dbg/projects/unix/libmupen64plus.dylib,
 * and EnableDebugger=True in the cfg). HI_BP=hex,hex..  HI_TRACE_FROM/TO=frame range  -> <outdir>/trace.txt */
static m64p_error (*pDebugSetRunState)(m64p_dbg_runstate);
static m64p_error (*pDebugStep)(void);
static void *(*pDebugGetCPUDataPtr)(m64p_dbg_cpu_data);
static int trace_from = -1, trace_to = -1;
static FILE *g_trace;
static unsigned bp_list[64]; static int n_bp;
static void dbg_init(void) { }
static void dbg_vi(void) { }
static void dbg_update(unsigned int pc)
{
    if (g_trace && (int)g_n >= trace_from && (int)g_n <= trace_to) {
        int64_t *r = (int64_t *)pDebugGetCPUDataPtr(M64P_CPU_REG_REG);
        uint64_t *fg = (uint64_t *)pDebugGetCPUDataPtr(M64P_CPU_REG_COP1_FGR_64);
        int hit = 0;
        for (int i = 0; i < n_bp; i++) if (bp_list[i] == pc) hit = 1;
        if (hit && r) {
            unsigned char *rd = (unsigned char *)MemGetPointer(M64P_DBG_PTR_RDRAM);
            char str[64] = ""; unsigned a2 = (unsigned)r[6];
            if (rd && (a2 & 0xFF800000u) == 0x80000000u) {
                int k = 0; for (; k < 63; k++) { char c = (char)rd[((a2 + k) & 0x7FFFFF) ^ 3]; if (!c) break; str[k] = (c >= 32 && c < 127) ? c : '?'; }
                str[k] = 0;
            }
            unsigned f12 = fg ? (unsigned)fg[12] : 0, f14 = fg ? (unsigned)fg[14] : 0;
            fprintf(g_trace, "%u %08x ra=%08x a0=%08x a1=%08x a2=%08x a3=%08x sp=%08x f12=%08x f14=%08x v0=%08x t1=%08x s2=%08x t6=%08x t7=%08x t8=%08x t9=%08x f0=%08x f4=%08x s=\"%s\"\n", g_n, pc,
                    (unsigned)r[31], (unsigned)r[4], (unsigned)r[5], (unsigned)r[6], (unsigned)r[7], (unsigned)r[29], f12, f14,
                    (unsigned)r[2], (unsigned)r[9], (unsigned)r[18], (unsigned)r[14], (unsigned)r[15], (unsigned)r[24], (unsigned)r[25],
                    fg ? (unsigned)fg[0] : 0, fg ? (unsigned)fg[4] : 0, str);
        }
    }
    pDebugSetRunState(M64P_DBG_RUNSTATE_RUNNING);
    pDebugStep();
}

/* windows: keep in sync with tools/hud/hi_windows.py */
static const unsigned WINDOWS[][2] = {
    {0x0002EB60, 0x10}, {0x00111940, 0x40}, {0x0013FEC0, 0x40}, {0x001403C0, 0x10},
    {0x00140620, 0x20}, {0x00143A00, 0x10}, {0x00149440, 0x10}, {0x00149780, 0x10},
    {0x00149AF0, 0x2A0}, {0x0014A100, 0x150}, {0x0014A250, 0x808}, {0x00156940, 0x400},
    {0x00152818, 0x3B8}, {0x001170F0, 0x10}, {0x001174B0, 0x10}, {0x00140A00, 0x10},
    {0x0013F1D0, 0x10}, {0x0013F2F0, 0x10}, {0x00151AD0, 0x10},
    {0x001543C0, 0x10}, {0x00157230, 0x10}, {0x001613A0, 0x10}, {0x00118E10, 0x20},
};
#define NW (sizeof WINDOWS / sizeof WINDOWS[0])

static void DebugCallback(void *c, int l, const char *m) { (void)c; if (l <= M64MSG_WARNING) fprintf(stderr, "[m64 %d] %s\n", l, m); }
static void StateCallback(void *c, m64p_core_param p, int v) { (void)c;(void)p;(void)v; }

static int in_list(const char *list, unsigned f)
{
    char buf[1024]; strncpy(buf, list, sizeof buf - 1); buf[sizeof buf - 1] = 0;
    for (char *t = strtok(buf, ","); t; t = strtok(NULL, ",")) if ((unsigned)atoi(t) == f) return 1;
    return 0;
}

static void FrameCallback(unsigned frame)
{
    (void)frame;
    unsigned f = g_n++;
    for (int i = 0; i < nS; i++) if (S[i].f == f && hi_set) hi_set(S[i].port, S[i].v);
    if ((int)f == load_at && load_path) {
        fprintf(stderr, "[m64hi] frame %u load %s -> %d\n", f, load_path, DoCommand(M64CMD_STATE_LOAD, 1, (void *)load_path));
    }
    unsigned char *r = (unsigned char *)MemGetPointer(M64P_DBG_PTR_RDRAM);
    if (r && dump_from >= 0 && (int)f >= dump_from && (int)f <= dump_to) {
        char p[512]; snprintf(p, sizeof p, "%s/w_%05u.bin", g_out, f);
        FILE *o = fopen(p, "wb");
        if (o) { for (unsigned i = 0; i < NW; i++) fwrite(r + WINDOWS[i][0], 1, WINDOWS[i][1], o); fclose(o); }
    }
    if (r && in_list(full_list, f)) {
        char p[512]; snprintf(p, sizeof p, "%s/full_%05u.bin", g_out, f);
        FILE *o = fopen(p, "wb"); if (o) { fwrite(r, 1, 0x800000, o); fclose(o); }
    }
    if (in_list(shot_list, f)) DoCommand(M64CMD_TAKE_NEXT_SCREENSHOT, 0, NULL);
    if (quit_at >= 0 && (int)f >= quit_at) DoCommand(M64CMD_STOP, 0, NULL);
}

static void *sym(void *h, const char *n) { void *p = dlsym(h, n); if (!p) { fprintf(stderr, "missing %s\n", n); exit(1); } return p; }
static int envi(const char *n, int d) { const char *v = getenv(n); return v ? atoi(v) : d; }

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "usage: m64hi rom script outdir [gfxplugin]\n"); return 1; }
    g_out = argv[3];
    FILE *sf = fopen(argv[2], "r");
    if (sf) { unsigned f, v; int p; while (nS < MAXS && fscanf(sf, "%u %d %x", &f, &p, &v) == 3) { S[nS].f = f; S[nS].port = p; S[nS].v = v; nS++; } fclose(sf); }
    load_path = getenv("HI_LOAD"); load_at = envi("HI_LOAD_AT", load_path ? 10 : -1);
    dump_from = envi("HI_DUMP_FROM", -1); dump_to = envi("HI_DUMP_TO", -1); quit_at = envi("HI_QUIT_AT", -1);
    if (getenv("HI_FULL")) strncpy(full_list, getenv("HI_FULL"), sizeof full_list - 1);
    if (getenv("HI_SHOT")) strncpy(shot_list, getenv("HI_SHOT"), sizeof shot_list - 1);

    const char *corepath = getenv("HI_CORE") ? getenv("HI_CORE") : "/opt/homebrew/opt/mupen64plus/lib/libmupen64plus.dylib";
    void *core = dlopen(corepath, RTLD_NOW);
    if (!core) { fprintf(stderr, "dlopen core: %s\n", dlerror()); return 1; }
    pfn_CoreStartup Startup = (pfn_CoreStartup)sym(core, "CoreStartup");
    DoCommand = (pfn_CoreDoCommand)sym(core, "CoreDoCommand");
    pfn_CoreAttachPlugin Attach = (pfn_CoreAttachPlugin)sym(core, "CoreAttachPlugin");
    MemGetPointer = (pfn_DebugMemGetPointer)sym(core, "DebugMemGetPointer");
    FILE *rf = fopen(argv[1], "rb"); if (!rf) { fprintf(stderr, "no ROM\n"); return 1; }
    fseek(rf, 0, SEEK_END); long rlen = ftell(rf); fseek(rf, 0, SEEK_SET);
    unsigned char *rom = malloc(rlen); if (fread(rom, 1, rlen, rf) != (size_t)rlen) return 1; fclose(rf);
    if (Startup(0x020000, getenv("HI_CFG") ? getenv("HI_CFG") : "/tmp/m64-hudinput/cfg", "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus",
                NULL, DebugCallback, NULL, StateCallback) != M64ERR_SUCCESS) { fprintf(stderr, "startup fail\n"); return 1; }
    if (DoCommand(M64CMD_ROM_OPEN, (int)rlen, rom) != M64ERR_SUCCESS) { fprintf(stderr, "rom open fail\n"); return 1; }
    const char *gfx = argc > 4 ? argv[4] : "/tmp/m64ctl/m64nullvideo.dylib";
    const char *plugins[] = { gfx, "/tmp/m64-hudinput/hifakeinput.dylib",
        "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-rsp-hle.dylib" };
    m64p_plugin_type types[] = { M64PLUGIN_GFX, M64PLUGIN_INPUT, M64PLUGIN_RSP };
    for (int i = 0; i < 3; i++) {
        void *h = dlopen(plugins[i], RTLD_NOW);
        if (!h) { fprintf(stderr, "dlopen %s: %s\n", plugins[i], dlerror()); return 1; }
        pfn_PluginStartup ps = (pfn_PluginStartup)dlsym(h, "PluginStartup");
        if (ps && ps(core, NULL, DebugCallback) != M64ERR_SUCCESS) return 1;
        if (Attach(types[i], h) != M64ERR_SUCCESS) { fprintf(stderr, "attach fail %s\n", plugins[i]); return 1; }
        if (i == 1) hi_set = (void (*)(int, unsigned))sym(h, "hi_set_buttons");
    }
    DoCommand(M64CMD_SET_FRAME_CALLBACK, 1, (void *)FrameCallback);
    if (getenv("HI_BP")) {
        char buf[1024]; strncpy(buf, getenv("HI_BP"), sizeof buf - 1); buf[sizeof buf - 1] = 0;
        for (char *t = strtok(buf, ","); t && n_bp < 64; t = strtok(NULL, ",")) bp_list[n_bp++] = (unsigned)strtoul(t, NULL, 16);
        trace_from = envi("HI_TRACE_FROM", 0); trace_to = envi("HI_TRACE_TO", 1 << 30);
        char p[512]; snprintf(p, sizeof p, "%s/trace.txt", g_out); g_trace = fopen(p, "w");
        pDebugSetRunState = sym(core, "DebugSetRunState"); pDebugStep = sym(core, "DebugStep");
        pDebugGetCPUDataPtr = sym(core, "DebugGetCPUDataPtr");
        m64p_error (*setcb)(void (*)(void), void (*)(unsigned int), void (*)(void)) = sym(core, "DebugSetCallbacks");
        m64p_error (*bpcmd)(m64p_dbg_bkp_command, unsigned int, m64p_breakpoint *) = sym(core, "DebugBreakpointCommand");
        setcb(dbg_init, dbg_update, dbg_vi);
        for (int i = 0; i < n_bp; i++) {
            m64p_breakpoint b; memset(&b, 0, sizeof b);
            b.address = bp_list[i]; b.endaddr = bp_list[i];
            b.flags = M64P_BKP_FLAG_ENABLED | M64P_BKP_FLAG_EXEC;
            fprintf(stderr, "[m64hi] bp 0x%08x -> %d\n", bp_list[i], bpcmd(M64P_BKP_CMD_ADD_STRUCT, 0, &b));
        }
    }
    int lim = getenv("HI_REALTIME") ? 1 : 0;
    DoCommand(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &lim);
    m64p_error e = DoCommand(M64CMD_EXECUTE, 0, NULL);
    fprintf(stderr, "[m64hi] execute returned %d after %u frames\n", e, g_n);
    if (g_trace) fclose(g_trace);
    ((void (*)(void))sym(core, "CoreShutdown"))();
    return 0;
}

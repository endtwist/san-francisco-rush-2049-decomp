/* m64rec (tools/audio/rec): headless mupen64plus driver for audio recording
 * sessions. Plugins: recvideo (null), recinput ($M64SCHED), rsprec (records
 * audio tasks, forwards to rsp-hle), recaudio (AI DAC capture).
 *
 *   m64rec ROM OUTDIR FRAMES
 * env: M64REC_BIN   dir holding the plugin dylibs (default /tmp/m64-audio2)
 *      M64REC_CFG   mupen config dir (default $M64REC_BIN/cfg)
 *      M64DUMPS     "f1,f2,..." VI frames at which to dump 8 MB RDRAM
 *                   (OUTDIR/rdram_fNNNNN.bin, raw = host-endian words)
 *      M64SHOTS     "f1,f2,..." VI frames at which to take a screenshot
 *      M64POKE      "frame:addr:hexbytes;..." write N64 bytes into RDRAM at that VI frame (designed
 *                   state, e.g. the per-player track-unlock array 0x80150DD8 = what the ALL
 *                   TRACKS cheat produces, references/unlocks-and-cheats.md)
 *      M64STATE     savestate to load at the first frame (other lanes' archived states,
 *                   e.g. dumps/render/states/battle_start.st: battle / stunt / track select)
 * M64REC_DIR is set to OUTDIR for the plugins.
 */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mupen64plus/m64p_common.h"
#include "mupen64plus/m64p_frontend.h"
#include "mupen64plus/m64p_plugin.h"

typedef m64p_error (*pfn_CoreStartup)(int, const char *, const char *, void *, ptr_DebugCallback, void *, ptr_StateCallback);
typedef m64p_error (*pfn_CoreDoCommand)(m64p_command, int, void *);
typedef m64p_error (*pfn_CoreAttachPlugin)(m64p_plugin_type, m64p_dynlib_handle);
typedef void *(*pfn_DebugMemGetPointer)(int);
typedef m64p_error (*pfn_PluginStartup)(m64p_dynlib_handle, void *, ptr_DebugCallback);

static pfn_CoreDoCommand DoCommand;
static pfn_DebugMemGetPointer MemGetPointer;
static unsigned g_limit;
static const char *g_out;
static unsigned g_dumps[256], g_ndumps, g_shots[256], g_nshots;

static void DebugCallback(void *c, int level, const char *msg) { (void)c; if (level <= M64MSG_WARNING) fprintf(stderr, "[m64 %d] %s\n", level, msg); }
static void StateCallback(void *c, m64p_core_param p, int v) { (void)c; (void)p; (void)v; }

static unsigned parse_list(const char *s, unsigned *v)
{
    unsigned n = 0;
    while (s && *s && n < 256) { v[n++] = (unsigned)strtoul(s, (char **)&s, 10); if (*s == ',') s++; else break; }
    return n;
}

static const char *g_state;
static int g_state_done;

static char g_poke[4096];

static void do_pokes(unsigned frame)
{
    char buf[4096], *save = NULL;
    snprintf(buf, sizeof buf, "%s", g_poke);
    for (char *t = strtok_r(buf, ";", &save); t; t = strtok_r(NULL, ";", &save)) {
        unsigned f = (unsigned)strtoul(t, &t, 10);
        if (f != frame || *t != ':') continue;
        unsigned a = (unsigned)strtoul(t + 1, &t, 16) & 0x7FFFFF;
        if (*t != ':') continue;
        unsigned char *r = MemGetPointer(M64P_DBG_PTR_RDRAM);
        for (t++; t[0] && t[1] && r; t += 2, a++) {
            char h[3] = {t[0], t[1], 0};
            r[a ^ 3] = (unsigned char)strtoul(h, NULL, 16);
        }
        fprintf(stderr, "poke at frame %u done\n", frame);
    }
}

static void FrameCallback(unsigned frame)
{
    if (g_poke[0]) do_pokes(frame);
    if (g_state && !g_state_done) {
        g_state_done = 1;
        if (DoCommand(M64CMD_STATE_LOAD, 0, (void *)g_state)) fprintf(stderr, "STATE_LOAD %s failed\n", g_state);
        else fprintf(stderr, "state %s loaded at frame %u\n", g_state, frame);
    }
    for (unsigned i = 0; i < g_ndumps; i++) if (g_dumps[i] == frame) {
        unsigned char *r = MemGetPointer(M64P_DBG_PTR_RDRAM);
        char p[600]; snprintf(p, sizeof p, "%s/rdram_f%05u.bin", g_out, frame);
        FILE *f = fopen(p, "wb"); if (f && r) { fwrite(r, 1, 0x800000, f); fclose(f); }
    }
    for (unsigned i = 0; i < g_nshots; i++) if (g_shots[i] == frame) DoCommand(M64CMD_TAKE_NEXT_SCREENSHOT, 0, NULL);
    if (frame >= g_limit) DoCommand(M64CMD_STOP, 0, NULL);
}

static void *sym(void *h, const char *n) { void *p = dlsym(h, n); if (!p) { fprintf(stderr, "missing %s\n", n); exit(1); } return p; }

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "usage: m64rec ROM OUTDIR FRAMES\n"); return 1; }
    g_out = argv[2]; g_limit = (unsigned)atoi(argv[3]);
    setenv("M64REC_DIR", g_out, 1);
    const char *bin = getenv("M64REC_BIN"); if (!bin) bin = "/tmp/m64-audio2";
    char cfg[600]; snprintf(cfg, sizeof cfg, "%s/cfg", bin);
    if (getenv("M64REC_CFG")) snprintf(cfg, sizeof cfg, "%s", getenv("M64REC_CFG"));
    g_ndumps = parse_list(getenv("M64DUMPS"), g_dumps);
    g_nshots = parse_list(getenv("M64SHOTS"), g_shots);
    g_state = getenv("M64STATE");
    if (getenv("M64POKE")) snprintf(g_poke, sizeof g_poke, "%s", getenv("M64POKE"));

    void *core = dlopen("/opt/homebrew/opt/mupen64plus/lib/libmupen64plus.dylib", RTLD_NOW);
    if (!core) { fprintf(stderr, "dlopen core: %s\n", dlerror()); return 1; }
    pfn_CoreStartup Startup = (pfn_CoreStartup)sym(core, "CoreStartup");
    DoCommand = (pfn_CoreDoCommand)sym(core, "CoreDoCommand");
    pfn_CoreAttachPlugin Attach = (pfn_CoreAttachPlugin)sym(core, "CoreAttachPlugin");
    MemGetPointer = (pfn_DebugMemGetPointer)sym(core, "DebugMemGetPointer");

    FILE *rf = fopen(argv[1], "rb"); if (!rf) { fprintf(stderr, "cannot open ROM\n"); return 1; }
    fseek(rf, 0, SEEK_END); long rlen = ftell(rf); fseek(rf, 0, SEEK_SET);
    unsigned char *rom = malloc(rlen);
    if (fread(rom, 1, rlen, rf) != (size_t)rlen) return 1;
    fclose(rf);
    if (Startup(0x020000, cfg, "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus", NULL, DebugCallback, NULL, StateCallback)) { fprintf(stderr, "CoreStartup failed\n"); return 1; }
    if (DoCommand(M64CMD_ROM_OPEN, (int)rlen, rom)) { fprintf(stderr, "ROM_OPEN failed\n"); return 1; }
    const char *names[] = { "recvideo.dylib", "recinput.dylib", "rsprec.dylib", "recaudio.dylib" };
    m64p_plugin_type types[] = { M64PLUGIN_GFX, M64PLUGIN_INPUT, M64PLUGIN_RSP, M64PLUGIN_AUDIO };
    for (int i = 0; i < 4; i++) {
        char p[600]; snprintf(p, sizeof p, "%s/%s", bin, names[i]);
        void *h = dlopen(p, RTLD_NOW);
        if (!h) { fprintf(stderr, "dlopen %s: %s\n", p, dlerror()); return 1; }
        pfn_PluginStartup ps = (pfn_PluginStartup)dlsym(h, "PluginStartup");
        if (ps && ps(core, NULL, DebugCallback)) { fprintf(stderr, "PluginStartup %s failed\n", p); return 1; }
        if (Attach(types[i], h)) { fprintf(stderr, "attach %s failed\n", p); return 1; }
    }
    DoCommand(M64CMD_SET_FRAME_CALLBACK, 1, (void *)FrameCallback);
    int lim = 0; DoCommand(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &lim);
    m64p_error e = DoCommand(M64CMD_EXECUTE, 0, NULL);
    fprintf(stderr, "execute returned %d\n", e);
    DoCommand(M64CMD_ROM_CLOSE, 0, NULL);
    ((void (*)(void))sym(core, "CoreShutdown"))();
    return 0;
}

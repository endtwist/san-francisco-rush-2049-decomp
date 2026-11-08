/* m64ctl: headless mupen64plus driver for ROM analysis (single-threaded).
 * Attaches rsp-hle + m64fakeinput. Video/audio use core dummies; VI/AI interrupts fire normally.
 * Control dir /tmp/m64ctl:
 *   buttons.txt - controller state (read by input plugin each poll; see m64fakeinput.c)
 *   status     - "frame N" written every ~30 frames by frame callback
 *   cmd        - one-shot commands processed at frame boundary (between frames):
 *       save <path> | load <path> | dump <path> | reset | quit
 */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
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
static char g_cmdpath[512];
static char g_statuspath[512];
static volatile unsigned g_frame = 0;
static int g_quit = 0;

static void DebugCallback(void *ctx, int level, const char *msg)
{
    (void)ctx;
    if (level <= M64MSG_WARNING) fprintf(stderr, "[m64 %d] %s\n", level, msg);
}
static void StateCallback(void *ctx, m64p_core_param p, int v) { (void)ctx;(void)p;(void)v; }

static void dump_rdram(const char *path)
{
    unsigned char *rdram = (unsigned char *)MemGetPointer(M64P_DBG_PTR_RDRAM);
    if (!rdram) { fprintf(stderr, "dump: no RDRAM ptr\n"); return; }
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "dump: cannot open %s\n", path); return; }
    fwrite(rdram, 1, 0x800000, f);
    fclose(f);
    fprintf(stderr, "dumped 8MB RDRAM -> %s\n", path);
}

static void FrameCallback(unsigned frame)
{
    g_frame = frame;
    {
        FILE *f = fopen("/tmp/m64-objects/frameinfo", "w");
        if (f) { fprintf(f, "frame %u\n", frame); fclose(f); }
    }
    /* objects workstream: when /tmp/m64-objects/rec exists, dump the regions
       listed in /tmp/m64-objects/regions.txt ("hexstart hexlen" per line,
       physical) every frame to /tmp/m64-objects/frames/f_<frame>.bin (raw,
       word-swapped like full dumps). */
    if (MemGetPointer && access("/tmp/m64-objects/rec", F_OK) == 0) {
        unsigned char *rdram = (unsigned char *)MemGetPointer(M64P_DBG_PTR_RDRAM);
        FILE *rf = fopen("/tmp/m64-objects/regions.txt", "r");
        if (rdram && rf) {
            char p[256];
            snprintf(p, sizeof p, "/tmp/m64-objects/frames/f_%06u.bin", frame);
            FILE *f = fopen(p, "wb");
            unsigned st, ln;
            while (f && fscanf(rf, "%x %x", &st, &ln) == 2)
                if (st + ln <= 0x800000) fwrite(rdram + st, 1, ln, f);
            if (f) fclose(f);
        }
        if (rf) fclose(rf);
    }
    if (g_quit) DoCommand(M64CMD_STOP, 0, NULL);
}

static void *open_sym(void *h, const char *name)
{
    void *p = dlsym(h, name);
    if (!p) { fprintf(stderr, "missing symbol %s\n", name); exit(1); }
    return p;
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: m64ctl rom.z64 [controldir]\n"); return 1; }
    const char *rompath = argv[1];
    const char *ctl = argc > 2 ? argv[2] : "/tmp/m64-objects";
    snprintf(g_cmdpath, sizeof g_cmdpath, "%s/cmd", ctl);
    snprintf(g_statuspath, sizeof g_statuspath, "%s/status", ctl);

    void *core = dlopen("/opt/homebrew/opt/mupen64plus/lib/libmupen64plus.dylib", RTLD_NOW);
    if (!core) { fprintf(stderr, "dlopen core: %s\n", dlerror()); return 1; }
    pfn_CoreStartup Startup = (pfn_CoreStartup)open_sym(core, "CoreStartup");
    DoCommand = (pfn_CoreDoCommand)open_sym(core, "CoreDoCommand");
    pfn_CoreAttachPlugin Attach = (pfn_CoreAttachPlugin)open_sym(core, "CoreAttachPlugin");
    MemGetPointer = (pfn_DebugMemGetPointer)open_sym(core, "DebugMemGetPointer");

    FILE *rf = fopen(rompath, "rb");
    if (!rf) { fprintf(stderr, "cannot open ROM\n"); return 1; }
    fseek(rf, 0, SEEK_END); long rlen = ftell(rf); fseek(rf, 0, SEEK_SET);
    unsigned char *rom = malloc(rlen);
    if (fread(rom, 1, rlen, rf) != (size_t)rlen) { fprintf(stderr, "ROM read fail\n"); return 1; }
    fclose(rf);

    if (Startup(0x020000, "/tmp/m64-objects/cfg2", "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus",
               NULL, DebugCallback, NULL, StateCallback) != M64ERR_SUCCESS) {
        fprintf(stderr, "CoreStartup failed\n"); return 1;
    }

    m64p_error e = DoCommand(M64CMD_ROM_OPEN, (int)rlen, rom);
    if (e != M64ERR_SUCCESS) { fprintf(stderr, "ROM_OPEN failed (%d)\n", e); return 1; }

    /* gfx(null), input, rsp — fully headless */
    const char *plugins[] = {
        "/tmp/m64-objects/m64nullvideo.dylib",
        "/tmp/m64-objects/m64fakeinput.dylib",
        "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-rsp-hle.dylib",
    };
    m64p_plugin_type types[] = { M64PLUGIN_GFX, M64PLUGIN_INPUT, M64PLUGIN_RSP };
    for (int i = 0; i < 3; i++) {
        void *h = dlopen(plugins[i], RTLD_NOW);
        if (!h) { fprintf(stderr, "dlopen %s: %s\n", plugins[i], dlerror()); return 1; }
        pfn_PluginStartup ps = (pfn_PluginStartup)dlsym(h, "PluginStartup");
        if (ps && ps(core, NULL, DebugCallback) != M64ERR_SUCCESS) {
            fprintf(stderr, "PluginStartup failed for %s\n", plugins[i]); return 1;
        }
        e = Attach(types[i], h);
        if (e != M64ERR_SUCCESS) { fprintf(stderr, "attach %s failed (%d)\n", plugins[i], e); return 1; }
    }

    DoCommand(M64CMD_SET_FRAME_CALLBACK, 1, (void *)FrameCallback);
    int zero = 0;
    int limiter = getenv("M64CTL_REALTIME") ? 1 : 0;
    DoCommand(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &limiter);
    unlink(g_cmdpath);

    e = DoCommand(M64CMD_EXECUTE, 0, NULL);   /* blocks until stopped */
    fprintf(stderr, "execute returned %d after %u frames\n", e, g_frame);
    DoCommand(M64CMD_STOP, 0, NULL);
    ((void (*)(void))open_sym(core, "CoreShutdown"))();
    return 0;
}

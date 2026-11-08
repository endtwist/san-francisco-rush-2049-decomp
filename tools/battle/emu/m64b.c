/* m64ctl: headless mupen64plus driver for ROM analysis (single-threaded).
 * Attaches rsp-hle + m64fakeinput. Video/audio use core dummies; VI/AI interrupts fire normally.
 * Control dir /tmp/m64-battle:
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
static char g_seq_prefix[400];
static int g_seq_left = 0, g_seq_idx = 0, g_seq_stride = 1, g_seq_ctr = 0;
static void dump_rdram(const char *path);

static void poll_cmd(void)
{
    /* one-shot commands: "save <path>", "load <path>", "shot <path>", "quit" */
    FILE *f = fopen(g_cmdpath, "r");
    if (!f) return;
    char line[600];
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "save ", 5) == 0) {
            char path[512]; sscanf(line + 5, "%s", path);
            fprintf(stderr, "cmd: state save -> %s (rc %d)\n", path, (int)DoCommand(M64CMD_STATE_SAVE, 1, path));
        } else if (strncmp(line, "load ", 5) == 0) {
            char path[512]; sscanf(line + 5, "%s", path);
            fprintf(stderr, "cmd: state load <- %s (rc %d)\n", path, (int)DoCommand(M64CMD_STATE_LOAD, 1, path));
        } else if (strncmp(line, "shot ", 5) == 0) {
            char path[512]; sscanf(line + 5, "%s", path);
            static unsigned char buf[640 * 480 * 4];
            m64p_error e = DoCommand(M64CMD_READ_SCREEN, 1, buf);
            FILE *o = fopen(path, "wb");
            if (o) { fwrite(buf, 1, sizeof buf, o); fclose(o); }
            fprintf(stderr, "cmd: frame read rc=%d -> %s\n", (int)e, path);
        } else if (strncmp(line, "dump ", 5) == 0) {
            char path[512]; sscanf(line + 5, "%s", path);
            dump_rdram(path);
        } else if (strncmp(line, "dumpn ", 6) == 0) {
            g_seq_stride = 1;
            sscanf(line + 6, "%s %d %d", g_seq_prefix, &g_seq_left, &g_seq_stride);
            if (g_seq_stride < 1) g_seq_stride = 1;
            g_seq_idx = 0; g_seq_ctr = 0;
        } else if (strncmp(line, "poke ", 5) == 0) {
            unsigned addr; char hex[256];
            if (sscanf(line + 5, "%x %255s", &addr, hex) == 2) {
                unsigned char *rd = (unsigned char *)MemGetPointer(M64P_DBG_PTR_RDRAM);
                unsigned p = addr & 0x7FFFFF;
                for (int i = 0; hex[2*i] && hex[2*i+1]; i++) {
                    unsigned b; sscanf(hex + 2*i, "%2x", &b);
                    rd[(p + i) ^ 3] = (unsigned char)b;
                }
                fprintf(stderr, "cmd: poke %08x %s\n", addr, hex);
            }
        } else if (strncmp(line, "reset", 5) == 0) {
            DoCommand(M64CMD_RESET, 0, NULL);
        } else if (strncmp(line, "quit", 4) == 0) {
            g_quit = 1;
        }
    }
    fclose(f);
    unlink(g_cmdpath);
}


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
        FILE *f = fopen("/tmp/m64-battle/play/frameinfo", "w");
        if (f) { fprintf(f, "frame %u\n", frame); fclose(f); }
    }
    /* screen-index poll for the navigator (frontend screen index @ 0x801613AC) */
    if (MemGetPointer && (frame % 10) == 0 && frame > 0) {
        unsigned char *rdram = (unsigned char *)MemGetPointer(M64P_DBG_PTR_RDRAM);
        if (rdram) {
            unsigned idx = (rdram[0x1613AC] << 24) | (rdram[0x1613AD] << 16) | (rdram[0x1613AE] << 8) | rdram[0x1613AF];
            unsigned idx2 = (rdram[0x1613AC]) | (rdram[0x1613AD] << 8) | (rdram[0x1613AE] << 16) | (rdram[0x1613AF] << 24);
            unsigned gm = (rdram[0x14A110]) | (rdram[0x14A111] << 8) | (rdram[0x14A112] << 16) | (rdram[0x14A113] << 24);
            FILE *f = fopen("/tmp/m64-battle/play/state", "w");
            if (f) { fprintf(f, "frame %u idx %08x idx2 %08x gm %u\n", frame, idx, idx2, gm); fclose(f); }
        }
    }
    if (g_seq_left > 0 && (g_seq_ctr++ % g_seq_stride) == 0) {
        char p[512];
        snprintf(p, sizeof p, "%s_%03d.bin", g_seq_prefix, g_seq_idx++);
        dump_rdram(p);
        g_seq_left--;
    }
    if (g_quit) DoCommand(M64CMD_STOP, 0, NULL);
    else poll_cmd();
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
    const char *ctl = argc > 2 ? argv[2] : "/tmp/m64-battle";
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

    if (Startup(0x020000, "/tmp/m64-battle/cfg", "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus",
               NULL, DebugCallback, NULL, StateCallback) != M64ERR_SUCCESS) {
        fprintf(stderr, "CoreStartup failed\n"); return 1;
    }

    m64p_error e = DoCommand(M64CMD_ROM_OPEN, (int)rlen, rom);
    if (e != M64ERR_SUCCESS) { fprintf(stderr, "ROM_OPEN failed (%d)\n", e); return 1; }

    /* gfx(null), input, rsp — fully headless */
    const char *plugins[] = {
        "/opt/homebrew/lib/mupen64plus/mupen64plus-video-glide64mk2.dylib",
        "/tmp/m64-battle/m64bin.dylib",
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
    int one = 1;
    DoCommand(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &one);
    unlink(g_cmdpath);

    e = DoCommand(M64CMD_EXECUTE, 0, NULL);   /* blocks until stopped */
    fprintf(stderr, "execute returned %d after %u frames\n", e, g_frame);
    DoCommand(M64CMD_STOP, 0, NULL);
    ((void (*)(void))open_sym(core, "CoreShutdown"))();
    return 0;
}

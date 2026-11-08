/* m64census: census-agent copy (PI-DMA log via patched core, env M64_PILOG; frame markers appended to the same log)
 * of the content-agent copy of m64play (control dir /tmp/m64-content).
 * cmd file (processed at frame boundary): save|load|shot|dump <path>, poke <hexaddr> <hexval32>, quit
 * shot writes raw 640x480 RGB (bottom-up) from M64CMD_READ_SCREEN.
 * state file: "frame N idx XXXXXXXX" (screen index @0x801613AC, de-swapped) every 10 frames.
 * env M64C_GFX=rice|glide (default glide), M64C_CFG=<cfgdir>, M64C_FAST=1 disables limiter. */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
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
static const char *CTL = "/tmp/m64-census";
static FILE *g_log; static unsigned g_lastidx = 0xFFFFFFFF;
static volatile unsigned g_frame = 0;
static int g_quit = 0;
static unsigned rd32(unsigned char *r, unsigned a){ a&=0x7FFFFF; return *(unsigned*)(r+a); } /* host LE word == N64 BE word (mupen stores words native) */
static void poll_cmd(void)
{
    char cmdpath[512]; snprintf(cmdpath, sizeof cmdpath, "%s/cmd", CTL);
    FILE *f = fopen(cmdpath, "r");
    if (!f) return;
    char line[600];
    unsigned char *rdram = (unsigned char *)MemGetPointer(M64P_DBG_PTR_RDRAM);
    while (fgets(line, sizeof line, f)) {
        char path[512] = "";
        sscanf(line, "%*s %511s", path);
        if (!strncmp(line, "save ", 5)) fprintf(stderr, "cmd: save %s rc %d\n", path, (int)DoCommand(M64CMD_STATE_SAVE, 1, path));
        else if (!strncmp(line, "load ", 5)) fprintf(stderr, "cmd: load %s rc %d\n", path, (int)DoCommand(M64CMD_STATE_LOAD, 1, path));
        else if (!strncmp(line, "shot ", 5)) {
            static unsigned char buf[640*480*4];
            m64p_error e = DoCommand(M64CMD_READ_SCREEN, 1, buf);
            FILE *o = fopen(path, "wb"); if (o) { fwrite(buf, 1, 640*480*3, o); fclose(o); }
            fprintf(stderr, "cmd: shot rc=%d -> %s (frame %u)\n", (int)e, path, g_frame);
        } else if (!strncmp(line, "dump ", 5)) {
            FILE *o = fopen(path, "wb"); if (o && rdram) { fwrite(rdram, 1, 0x800000, o); fclose(o); }
            fprintf(stderr, "cmd: dump -> %s (frame %u)\n", path, g_frame);
        } else if (!strncmp(line, "poke ", 5)) {
            unsigned a, v; if (sscanf(line + 5, "%x %x", &a, &v) == 2 && rdram) { *(unsigned*)(rdram + (a & 0x7FFFFC)) = v; fprintf(stderr, "cmd: poke %08x=%08x\n", a, v); }
        } else if (!strncmp(line, "pokeb ", 6)) {
            unsigned a, v; if (sscanf(line + 6, "%x %x", &a, &v) == 2 && rdram) { rdram[(a & 0x7FFFFF) ^ 3] = (unsigned char)v; fprintf(stderr, "cmd: pokeb %08x=%02x\n", a, v); }
        } else if (!strncmp(line, "pokeh ", 6)) {
            unsigned a, v; if (sscanf(line + 6, "%x %x", &a, &v) == 2 && rdram) { *(unsigned short*)(rdram + ((a & 0x7FFFFE) ^ 2)) = (unsigned short)v; fprintf(stderr, "cmd: pokeh %08x=%04x\n", a, v); }
        } else if (!strncmp(line, "mark ", 5)) { if (g_log) fprintf(g_log, "M %u %s", g_frame, line + 5); }
        else if (!strncmp(line, "quit", 4)) g_quit = 1;
    }
    fclose(f);
    unlink(cmdpath);
}
static void DebugCallback(void *ctx, int level, const char *msg){ (void)ctx; if (level <= M64MSG_WARNING) fprintf(stderr, "[m64 %d] %s\n", level, msg); }
static void StateCallback(void *ctx, m64p_core_param p, int v){ (void)ctx;(void)p;(void)v; }
static void FrameCallback(unsigned frame)
{
    g_frame = frame;
    if (!g_log && getenv("M64_PILOG")) { g_log = fopen(getenv("M64_PILOG"), "a"); if (g_log) setvbuf(g_log, NULL, _IOLBF, 0); }
    if (g_log && MemGetPointer) {
        unsigned char *r = (unsigned char *)MemGetPointer(M64P_DBG_PTR_RDRAM);
        unsigned idx = r ? rd32(r, 0x1613AC) : 0;
        if (idx != g_lastidx || frame % 60 == 0) { fprintf(g_log, "F %u %08x\n", frame, idx); g_lastidx = idx; }
    }
    if (MemGetPointer && (frame % 10) == 0) {
        unsigned char *r = (unsigned char *)MemGetPointer(M64P_DBG_PTR_RDRAM);
        if (r) {
            char p[512]; snprintf(p, sizeof p, "%s/state.tmp", CTL);
            FILE *f = fopen(p, "w");
            if (f) { fprintf(f, "frame %u idx %08x\n", frame, rd32(r, 0x1613AC)); fclose(f);
                     char q[512]; snprintf(q, sizeof q, "%s/state", CTL); rename(p, q); }
        }
    }
    if (g_quit) DoCommand(M64CMD_STOP, 0, NULL); else poll_cmd();
}
static void *open_sym(void *h, const char *name){ void *p = dlsym(h, name); if (!p) { fprintf(stderr, "missing %s\n", name); exit(1);} return p; }
int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: m64c rom\n"); return 1; }
    const char *cfg = getenv("M64C_CFG") ? getenv("M64C_CFG") : "/tmp/m64-census/cfg";
    const char *gfx = getenv("M64C_GFX");
    void *core = dlopen(getenv("M64_CORE") ? getenv("M64_CORE") : "/tmp/m64-census/core/projects/unix/libmupen64plus.dylib", RTLD_NOW);
    if (!core) { fprintf(stderr, "dlopen core: %s\n", dlerror()); return 1; }
    pfn_CoreStartup Startup = (pfn_CoreStartup)open_sym(core, "CoreStartup");
    DoCommand = (pfn_CoreDoCommand)open_sym(core, "CoreDoCommand");
    pfn_CoreAttachPlugin Attach = (pfn_CoreAttachPlugin)open_sym(core, "CoreAttachPlugin");
    MemGetPointer = (pfn_DebugMemGetPointer)open_sym(core, "DebugMemGetPointer");
    FILE *rf = fopen(argv[1], "rb"); if (!rf) { fprintf(stderr, "no ROM\n"); return 1; }
    fseek(rf, 0, SEEK_END); long rlen = ftell(rf); fseek(rf, 0, SEEK_SET);
    unsigned char *rom = malloc(rlen); if (fread(rom, 1, rlen, rf) != (size_t)rlen) return 1; fclose(rf);
    if (Startup(0x020000, cfg, "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus", NULL, DebugCallback, NULL, StateCallback) != M64ERR_SUCCESS) { fprintf(stderr, "startup fail\n"); return 1; }
    if (DoCommand(M64CMD_ROM_OPEN, (int)rlen, rom) != M64ERR_SUCCESS) { fprintf(stderr, "rom open fail\n"); return 1; }
    const char *plugins[] = {
        (gfx && !strcmp(gfx, "rice")) ? "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-video-rice.dylib"
                                      : "/opt/homebrew/lib/mupen64plus/mupen64plus-video-glide64mk2.dylib",
        "/tmp/m64-census/m64fakeinput.dylib",
        "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-rsp-hle.dylib" };
    m64p_plugin_type types[] = { M64PLUGIN_GFX, M64PLUGIN_INPUT, M64PLUGIN_RSP };
    for (int i = 0; i < 3; i++) {
        void *h = dlopen(plugins[i], RTLD_NOW); if (!h) { fprintf(stderr, "dlopen %s: %s\n", plugins[i], dlerror()); return 1; }
        pfn_PluginStartup ps = (pfn_PluginStartup)dlsym(h, "PluginStartup");
        if (ps && ps(core, NULL, DebugCallback) != M64ERR_SUCCESS) { fprintf(stderr, "plugin startup fail %s\n", plugins[i]); return 1; }
        if (Attach(types[i], h) != M64ERR_SUCCESS) { fprintf(stderr, "attach fail %s\n", plugins[i]); return 1; }
    }
    DoCommand(M64CMD_SET_FRAME_CALLBACK, 1, (void *)FrameCallback);
    int lim = getenv("M64C_FAST") ? 0 : 1;
    DoCommand(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &lim);
    char cmdpath[512]; snprintf(cmdpath, sizeof cmdpath, "%s/cmd", CTL); unlink(cmdpath);
    m64p_error e = DoCommand(M64CMD_EXECUTE, 0, NULL);
    fprintf(stderr, "execute returned %d after %u frames\n", e, g_frame);
    DoCommand(M64CMD_STOP, 0, NULL);
    ((void (*)(void))open_sym(core, "CoreShutdown"))();
    return 0;
}

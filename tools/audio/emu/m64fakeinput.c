/* m64fakeinput: fake N64 input plugin driven by files.
 * buttons.txt: "<port> <hexvalue>" per line; bits 0-15 buttons, 16-23 stick X, 24-31 stick Y.
 * cmd: processed inside GetKeys (emu thread): save <p> | load <p> | dump <p> | reset | quit
 * status: poll count + current buttons.
 */
#include <stdio.h>
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "mupen64plus/m64p_common.h"
#include "mupen64plus/m64p_plugin.h"
#include "mupen64plus/m64p_frontend.h"
#include "mupen64plus/m64p_types.h"

static m64p_dynlib_handle g_core;
static unsigned g_polls;
static unsigned g_v[4];
static int g_quit;
static m64p_error (*g_DoCommand)(m64p_command, int, void *);
static void *(*g_MemGetPointer)(int);

EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *PluginType, int *PluginVersion,
                                       int *APIVersion, const char **PluginNamePtr, int *Capabilities)
{
    if (PluginType) *PluginType = M64PLUGIN_INPUT;
    if (PluginVersion) *PluginVersion = 0x010000;
    if (APIVersion) *APIVersion = 0x020106;
    if (PluginNamePtr) *PluginNamePtr = "m64fakeinput";
    if (Capabilities) *Capabilities = 0;
    return M64ERR_SUCCESS;
}

EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle CoreLibHandle, void *Context, ptr_DebugCallback DebugCallback)
{
    (void)Context; (void)DebugCallback;
    g_core = CoreLibHandle;
    g_DoCommand = (void *)dlsym(CoreLibHandle, "CoreDoCommand");
    g_MemGetPointer = (void *)dlsym(CoreLibHandle, "DebugMemGetPointer");
    return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginShutdown(void) { return M64ERR_SUCCESS; }

EXPORT int CALL RomOpen(void) { return 1; }
EXPORT void CALL RomClosed(void) {}
EXPORT void CALL InitiateControllers(CONTROL_INFO ControlInfo)
{
    for (int i = 0; i < 4; i++) {
        ControlInfo.Controls[i].Present = 1;
        ControlInfo.Controls[i].RawData = 0;
        ControlInfo.Controls[i].Plugin = PLUGIN_MEMPAK;
    }
}

static void read_buttons(void)
{
    FILE *f = fopen("/tmp/m64-audio/emu/buttons.txt", "r");
    if (!f) return;
    for (;;) {
        int port; unsigned v;
        if (fscanf(f, "%d %x", &port, &v) != 2) break;
        if (port >= 0 && port < 4) g_v[port] = v;
        char rest[256]; if (!fgets(rest, sizeof rest, f)) break;
    }
    fclose(f);
}

static void dump_rdram(const char *path)
{
    if (!g_MemGetPointer) { fprintf(stderr, "[fakeinput] no mem ptr fn\n"); return; }
    unsigned char *rdram = (unsigned char *)g_MemGetPointer(M64P_DBG_PTR_RDRAM);
    if (!rdram) { fprintf(stderr, "[fakeinput] no RDRAM\n"); return; }
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "[fakeinput] dump open fail %s\n", path); return; }
    fwrite(rdram, 1, 0x800000, f);
    fclose(f);
    fprintf(stderr, "[fakeinput] dumped 8MB -> %s\n", path);
}

static void process_cmd(void)
{
    if (access("/tmp/m64-audio/emu/cmd", F_OK) != 0) return;
    FILE *f = fopen("/tmp/m64-audio/emu/cmd", "r");
    if (!f) return;
    char line[512];
    if (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\n")] = 0;
        char arg[400] = "";
        sscanf(line, "%*s %399s", arg);
        if (!strncmp(line, "save ", 5)) {
            if (g_DoCommand) fprintf(stderr, "[fakeinput] save %s -> %d\n", arg,
                g_DoCommand(M64CMD_STATE_SAVE, 1, (void *)arg));
        } else if (!strncmp(line, "load ", 5)) {
            if (g_DoCommand) fprintf(stderr, "[fakeinput] load %s -> %d\n", arg,
                g_DoCommand(M64CMD_STATE_LOAD, 1, (void *)arg));
        } else if (!strncmp(line, "dump ", 5)) {
            dump_rdram(arg);
        } else if (!strcmp(line, "shot")) {
            if (g_DoCommand) g_DoCommand(M64CMD_TAKE_NEXT_SCREENSHOT, 0, NULL);
            fprintf(stderr, "[fakeinput] screenshot requested\n");
        } else if (!strcmp(line, "reset")) {
            if (g_DoCommand) g_DoCommand(M64CMD_RESET, 0, NULL);
            fprintf(stderr, "[fakeinput] reset\n");
        } else if (!strcmp(line, "quit")) {
            g_quit = 1;
            fprintf(stderr, "[fakeinput] quit\n");
        }
    }
    fclose(f);
    unlink("/tmp/m64-audio/emu/cmd");
}

/* deterministic schedule: $M64SCHED lines "first_poll last_poll port hexvalue" */
static unsigned sched_n, sched_a[256], sched_b[256], sched_p[256], sched_v[256]; static int sched_loaded;
static int sched_lookup(int port, unsigned *v)
{
    if (!sched_loaded) {
        sched_loaded = 1; const char *p = getenv("M64SCHED"); FILE *f = p ? fopen(p, "r") : NULL;
        if (f) { while (sched_n < 256 && fscanf(f, "%u %u %u %x", &sched_a[sched_n], &sched_b[sched_n], &sched_p[sched_n], &sched_v[sched_n]) == 4) sched_n++; fclose(f); }
        sched_loaded = f ? 2 : 1;
    }
    if (sched_loaded != 2) return 0;
    *v = 0;
    for (unsigned i = 0; i < sched_n; i++) if ((int)sched_p[i] == port && g_polls >= sched_a[i] && g_polls <= sched_b[i]) *v = sched_v[i];
    return 1;
}

EXPORT void CALL GetKeys(int Control, BUTTONS *Keys)
{
    g_polls++;
    read_buttons();
    { unsigned sv; if (Control >= 0 && Control < 4 && sched_lookup(Control, &sv)) g_v[Control] = sv; }
    process_cmd();
    unsigned v = (Control >= 0 && Control < 4) ? g_v[Control] : 0;
    Keys->Value = (unsigned short)(v & 0xFFFF);
    int8_t sx = (int8_t)((v >> 16) & 0xFF), sy = (int8_t)((v >> 24) & 0xFF);
    Keys->X_AXIS = sx; Keys->Y_AXIS = sy;
    if (g_quit && g_DoCommand) g_DoCommand(M64CMD_STOP, 0, NULL);
    if ((g_polls & 0x3FF) == 0) {
        FILE *f = fopen("/tmp/m64-audio/emu/status", "w");
        if (f) { fprintf(f, "polls %u\nbuttons0 0x%08x\n", g_polls, g_v[0]); fclose(f); }
    }
}

EXPORT void CALL ControllerCommand(int Control, unsigned char *Command) { (void)Control; (void)Command; }
EXPORT void CALL ReadController(int Control, unsigned char *Command) { (void)Control; (void)Command; }
EXPORT void CALL SDL_KeyDown(int keymod, int keysym) { (void)keymod; (void)keysym; }
EXPORT void CALL SDL_KeyUp(int keymod, int keysym) { (void)keymod; (void)keysym; }

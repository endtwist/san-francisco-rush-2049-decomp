/* coverage/1/tools/emu/cov1input.c — scripted N64 input plugin for the wave-2 ui
 * capture emulator (built into /tmp/m64-cov1/dbg, never /tmp/m64ctl).
 * Script ($COV1_INPUT_SCRIPT): lines "POLL HEX" — from controller-0 poll POLL on,
 * port 0 reads HEX (bits 0-15 buttons, 16-23 stick X, 24-31 stick Y); '#' comments.
 * Buttons: 0x0001 R-dpad 0x0002 L-dpad 0x0004 D-dpad 0x0008 U-dpad 0x0010 START
 *          0x0020 Z 0x0040 B 0x0080 A 0x1000 R 0x2000 L. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m64p_common.h"
#include "m64p_frontend.h"
#include "m64p_plugin.h"
#include "m64p_types.h"

static unsigned g_polls;
/* coverage/1: frame-script override from cov1cap (COV1_FRAME_SCRIPT "btn"); -1 = use the poll script */
EXPORT volatile int cov1_btn = -1;
static unsigned g_at[4096], g_val[4096];
static int g_n, g_k;
unsigned w2_polls(void) { return g_polls; }

EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *t, int *v, int *api, const char **name, int *caps)
{
    if (t) *t = M64PLUGIN_INPUT; if (v) *v = 0x010000; if (api) *api = 0x020106;
    if (name) *name = "w2input"; if (caps) *caps = 0;
    return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle h, void *c, ptr_DebugCallback d)
{
    (void)h; (void)c; (void)d;
    const char *p = getenv("COV1_INPUT_SCRIPT");
    FILE *f = p ? fopen(p, "r") : NULL;
    char line[256];
    while (f && fgets(line, sizeof line, f) && g_n < 4096) {
        unsigned a, v;
        if (line[0] == '#') continue;
        if (sscanf(line, "%u %x", &a, &v) == 2) { g_at[g_n] = a; g_val[g_n] = v; g_n++; }
    }
    if (f) fclose(f);
    fprintf(stderr, "[w2input] %d script lines\n", g_n);
    return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginShutdown(void) { return M64ERR_SUCCESS; }
EXPORT int CALL RomOpen(void) { return 1; }
EXPORT void CALL RomClosed(void) {}
EXPORT void CALL InitiateControllers(CONTROL_INFO ci)
{
    for (int i = 0; i < 4; i++) { ci.Controls[i].Present = i == 0; ci.Controls[i].RawData = 0; ci.Controls[i].Plugin = PLUGIN_MEMPAK; }
}
EXPORT void CALL GetKeys(int Control, BUTTONS *Keys)
{
    unsigned v = 0;
    if (Control == 0) {
        g_polls++;
        while (g_k + 1 < g_n && g_at[g_k + 1] <= g_polls) g_k++;
        if (g_n && g_at[g_k] <= g_polls) v = g_val[g_k];
        if (cov1_btn >= 0) v = (unsigned)cov1_btn;
    }
    Keys->Value = (unsigned short)(v & 0xFFFF);
    Keys->X_AXIS = (int8_t)((v >> 16) & 0xFF);
    Keys->Y_AXIS = (int8_t)((v >> 24) & 0xFF);
}
EXPORT void CALL ControllerCommand(int c, unsigned char *cmd) { (void)c; (void)cmd; }
EXPORT void CALL ReadController(int c, unsigned char *cmd) { (void)c; (void)cmd; }
EXPORT void CALL SDL_KeyDown(int a, int b) { (void)a; (void)b; }
EXPORT void CALL SDL_KeyUp(int a, int b) { (void)a; (void)b; }

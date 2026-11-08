/* recinput (tools/audio/rec): deterministic N64 input plugin.
 * $M64SCHED: lines "first_poll last_poll port hexvalue" (poll = GetKeys call,
 * ~2 per video frame in menus); '#' lines are comments. Buttons: A 0x80,
 * B 0x40, Z 0x20, START 0x10, D-up 0x08, D-down 0x04, D-left 0x02,
 * D-right 0x01; bits 16-23 stick X, 24-31 stick Y (hexvalue as in
 * tools/audio/emu/m64fakeinput.c). Writes "polls N" to $M64REC_DIR/polls at exit.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "mupen64plus/m64p_common.h"
#include "mupen64plus/m64p_plugin.h"
#include "mupen64plus/m64p_types.h"

static unsigned g_polls;
#define NS 4096
static unsigned sn, sa[NS], sb[NS], sp[NS], sv[NS];

EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *t, int *v, int *a, const char **n, int *c)
{
    if (t) *t = M64PLUGIN_INPUT; if (v) *v = 0x010000; if (a) *a = 0x020106;
    if (n) *n = "recinput"; if (c) *c = 0; return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle h, void *c, void (*d)(void *, int, const char *))
{
    (void)h; (void)c; (void)d;
    const char *p = getenv("M64SCHED");
    FILE *f = p ? fopen(p, "r") : NULL;
    char line[256];
    while (f && sn < NS && fgets(line, sizeof line, f)) {
        if (line[0] == '#') continue;
        if (sscanf(line, "%u %u %u %x", &sa[sn], &sb[sn], &sp[sn], &sv[sn]) == 4) sn++;
    }
    if (f) fclose(f);
    return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginShutdown(void)
{
    const char *d = getenv("M64REC_DIR"); char p[600];
    snprintf(p, sizeof p, "%s/polls", d ? d : ".");
    FILE *f = fopen(p, "w"); if (f) { fprintf(f, "polls %u\n", g_polls); fclose(f); }
    return M64ERR_SUCCESS;
}
EXPORT int CALL RomOpen(void) { return 1; }
EXPORT void CALL RomClosed(void) {}
EXPORT void CALL InitiateControllers(CONTROL_INFO ci)
{
    for (int i = 0; i < 4; i++) { ci.Controls[i].Present = i == 0; ci.Controls[i].RawData = 0; ci.Controls[i].Plugin = PLUGIN_MEMPAK; }
}
EXPORT void CALL GetKeys(int port, BUTTONS *k)
{
    if (port == 0) g_polls++;
    unsigned v = 0;
    for (unsigned i = 0; i < sn; i++) if ((int)sp[i] == port && g_polls >= sa[i] && g_polls <= sb[i]) v = sv[i];
    k->Value = (unsigned short)(v & 0xFFFF);
    k->X_AXIS = (int8_t)((v >> 16) & 0xFF);
    k->Y_AXIS = (int8_t)((v >> 24) & 0xFF);
}
EXPORT void CALL ControllerCommand(int c, unsigned char *x) { (void)c; (void)x; }
EXPORT void CALL ReadController(int c, unsigned char *x) { (void)c; (void)x; }
EXPORT void CALL SDL_KeyDown(int a, int b) { (void)a; (void)b; }
EXPORT void CALL SDL_KeyUp(int a, int b) { (void)a; (void)b; }

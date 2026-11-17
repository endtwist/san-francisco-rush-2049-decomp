/* tools/gate/emu/sfinput.c — input plugin of the snapfree emulator driver.
 * Four controllers, NO Controller Pak (PLUGIN_NONE: the boot's PIF model, references/boot-and-threads.md).
 * Buttons come from the front end (m64sf) through its exported array sf_buttons[4]
 * (bits 0-15 BUTTONS.Value, 16-23 stick x, 24-31 stick y). Development tool only. */
#include <stdio.h>
#include <dlfcn.h>
#include <stdint.h>
#include "mupen64plus/m64p_common.h"
#include "mupen64plus/m64p_plugin.h"
#include "mupen64plus/m64p_types.h"

static volatile unsigned *g_btn;
static void (*g_tick)(void);

EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *t, int *v, int *api, const char **name, int *caps)
{
    if (t) *t = M64PLUGIN_INPUT;
    if (v) *v = 0x010000;
    if (api) *api = 0x020106;
    if (name) *name = "sfinput";
    if (caps) *caps = 0;
    return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle core, void *ctx, void (*cb)(void *, int, const char *))
{
    (void)core; (void)ctx; (void)cb;
    g_btn = (volatile unsigned *)dlsym(RTLD_DEFAULT, "sf_buttons");
    g_tick = (void (*)(void))dlsym(RTLD_DEFAULT, "sf_tick");
    if (!g_btn) fprintf(stderr, "[sfinput] sf_buttons not exported by the front end\n");
    return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginShutdown(void) { return M64ERR_SUCCESS; }
EXPORT int CALL RomOpen(void) { return 1; }
EXPORT void CALL RomClosed(void) {}
EXPORT void CALL InitiateControllers(CONTROL_INFO ci)
{
    for (int i = 0; i < 4; i++) { ci.Controls[i].Present = 1; ci.Controls[i].RawData = 0; ci.Controls[i].Plugin = PLUGIN_NONE; }
}
EXPORT void CALL GetKeys(int c, BUTTONS *k)
{
    if (c == 0 && g_tick) g_tick();
    unsigned v = (g_btn && c >= 0 && c < 4) ? g_btn[c] : 0;
    k->Value = (unsigned short)(v & 0xFFFF);
    k->X_AXIS = (int8_t)((v >> 16) & 0xFF);
    k->Y_AXIS = (int8_t)((v >> 24) & 0xFF);
}
EXPORT void CALL ControllerCommand(int c, unsigned char *cmd) { (void)c; (void)cmd; }
EXPORT void CALL ReadController(int c, unsigned char *cmd) { (void)c; (void)cmd; }
EXPORT void CALL SDL_KeyDown(int m, int s) { (void)m; (void)s; }
EXPORT void CALL SDL_KeyUp(int m, int s) { (void)m; (void)s; }

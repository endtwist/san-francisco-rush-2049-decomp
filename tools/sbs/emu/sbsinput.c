/* sbsinput: input plugin of the sbs emulator (docs/081). DEVELOPMENT ONLY.
 * GetKeys asks the frontend (sbsin_get, set by m64sbs through dlsym) for the pad word of the
 * CURRENT sbs frame, so the value an SI read returns depends only on the game_loop entry count,
 * exactly like the runner's pad hook. Word layout (mupen BUTTONS): bits 0-15 buttons, 16-23 X,
 * 24-31 Y. sbsin_present / sbsin_pak are read at InitiateControllers (frontend fills them). */
#include <stdint.h>
#include "mupen64plus/m64p_common.h"
#include "mupen64plus/m64p_plugin.h"
#include "mupen64plus/m64p_frontend.h"

EXPORT unsigned (*sbsin_get)(int ch);
EXPORT int sbsin_present[4] = { 1, 1, 1, 1 };
EXPORT int sbsin_pak[4] = { PLUGIN_NONE, PLUGIN_NONE, PLUGIN_NONE, PLUGIN_NONE };
EXPORT unsigned sbsin_polls;

EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *t, int *v, int *api, const char **name, int *caps)
{
    if (t) *t = M64PLUGIN_INPUT;
    if (v) *v = 0x010000;
    if (api) *api = 0x020106;
    if (name) *name = "sbsinput";
    if (caps) *caps = 0;
    return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle h, void *c, ptr_DebugCallback d) { (void)h; (void)c; (void)d; return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginShutdown(void) { return M64ERR_SUCCESS; }
EXPORT int CALL RomOpen(void) { return 1; }
EXPORT void CALL RomClosed(void) {}
EXPORT void CALL InitiateControllers(CONTROL_INFO ci)
{
    for (int i = 0; i < 4; i++) { ci.Controls[i].Present = sbsin_present[i]; ci.Controls[i].RawData = 0; ci.Controls[i].Plugin = sbsin_pak[i]; }
}
EXPORT void CALL GetKeys(int ch, BUTTONS *k)
{
    sbsin_polls++;
    unsigned v = (sbsin_get && ch >= 0 && ch < 4) ? sbsin_get(ch) : 0;
    k->Value = (unsigned short)(v & 0xFFFF);
    k->X_AXIS = (int8_t)((v >> 16) & 0xFF);
    k->Y_AXIS = (int8_t)((v >> 24) & 0xFF);
}
EXPORT void CALL ControllerCommand(int c, unsigned char *cmd) { (void)c; (void)cmd; }
EXPORT void CALL ReadController(int c, unsigned char *cmd) { (void)c; (void)cmd; }
EXPORT void CALL SDL_KeyDown(int a, int b) { (void)a; (void)b; }
EXPORT void CALL SDL_KeyUp(int a, int b) { (void)a; (void)b; }

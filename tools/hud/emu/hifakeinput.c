/* hifakeinput: scripted N64 input plugin for m64hi (hud/input workstream private copy).
 * Values are pushed by the frontend each VI frame via hi_set_buttons(); no files are read. */
#include <stdint.h>
#include "mupen64plus/m64p_common.h"
#include "mupen64plus/m64p_plugin.h"
#include "mupen64plus/m64p_frontend.h"
static unsigned g_v[4];
EXPORT void CALL hi_set_buttons(int port, unsigned v) { if (port >= 0 && port < 4) g_v[port] = v; }
EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *t, int *pv, int *av, const char **n, int *c)
{ if (t) *t = M64PLUGIN_INPUT; if (pv) *pv = 0x010000; if (av) *av = 0x020106; if (n) *n = "hifakeinput"; if (c) *c = 0; return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle h, void *c, ptr_DebugCallback d) { (void)h;(void)c;(void)d; return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginShutdown(void) { return M64ERR_SUCCESS; }
EXPORT int CALL RomOpen(void) { return 1; }
EXPORT void CALL RomClosed(void) {}
EXPORT void CALL InitiateControllers(CONTROL_INFO ci)
{ for (int i = 0; i < 4; i++) { ci.Controls[i].Present = 1; ci.Controls[i].RawData = 0; ci.Controls[i].Plugin = PLUGIN_MEMPAK; } }
EXPORT void CALL GetKeys(int ctl, BUTTONS *k)
{
    unsigned v = (ctl >= 0 && ctl < 4) ? g_v[ctl] : 0;
    k->Value = (unsigned short)(v & 0xFFFF);
    k->X_AXIS = (int8_t)((v >> 16) & 0xFF); k->Y_AXIS = (int8_t)((v >> 24) & 0xFF);
}
EXPORT void CALL ControllerCommand(int c, unsigned char *x) { (void)c;(void)x; }
EXPORT void CALL ReadController(int c, unsigned char *x) { (void)c;(void)x; }
EXPORT void CALL SDL_KeyDown(int a, int b) { (void)a;(void)b; }
EXPORT void CALL SDL_KeyUp(int a, int b) { (void)a;(void)b; }

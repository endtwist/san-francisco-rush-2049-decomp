/* covinput: fake N64 input plugin for the cov10 reach map (docs/079).
 * The frontend (m64cov) writes the pad words straight into covin_pad[] (dlsym on this
 * plugin's handle) at frame boundaries, so input is frame-exact and deterministic.
 * covin_pad[p]: bits 0-15 buttons (mupen BUTTONS layout: R_DPAD 0x1 L_DPAD 0x2 D_DPAD 0x4
 * U_DPAD 0x8 START 0x10 Z 0x20 B 0x40 A 0x80 R_C 0x100 L_C 0x200 D_C 0x400 U_C 0x800
 * R 0x1000 L 0x2000), bits 16-23 stick X (s8), bits 24-31 stick Y (s8).
 * covin_present[p] / covin_pak[p] (PLUGIN_NONE 1, MEMPAK 2, RUMBLE_PAK 3) are read once at
 * InitiateControllers; the frontend fills them from M64COV_PADS before attaching.
 * Hot-plug (batch 12, docs/085): covin_set_pak(p, type) / covin_set_present(p, on) write the core's
 * CONTROL array (the pointer InitiateControllers received). The core's input backend
 * (plugins_compat/input_plugin_compat.c) sees a changed Controls[p].Plugin at its next poll,
 * disconnects the pak at once and connects the new one PAK_SWITCH_DELAY (20) polls later: the
 * pak-removed / pak-inserted sequence of real hardware. Present = 0 makes the poll fail (no pad). */
#include <stdio.h>
#include <stdint.h>
#include "mupen64plus/m64p_common.h"
#include "mupen64plus/m64p_plugin.h"
#include "mupen64plus/m64p_frontend.h"

EXPORT volatile unsigned covin_pad[4];
EXPORT int covin_present[4] = { 1, 1, 1, 1 };
EXPORT int covin_pak[4] = { PLUGIN_MEMPAK, PLUGIN_MEMPAK, PLUGIN_MEMPAK, PLUGIN_MEMPAK };
EXPORT unsigned covin_polls;
static CONTROL *g_controls;            /* the core's Controls[4] */

EXPORT int covin_set_pak(int p, int type)
{
    if (!g_controls || p < 0 || p > 3) return -1;
    g_controls[p].Plugin = type;
    covin_pak[p] = type;
    return 0;
}
EXPORT int covin_set_present(int p, int on)
{
    if (!g_controls || p < 0 || p > 3) return -1;
    g_controls[p].Present = on;
    covin_present[p] = on;
    return 0;
}

EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *PluginType, int *PluginVersion,
                                       int *APIVersion, const char **PluginNamePtr, int *Capabilities)
{
    if (PluginType) *PluginType = M64PLUGIN_INPUT;
    if (PluginVersion) *PluginVersion = 0x010000;
    if (APIVersion) *APIVersion = 0x020106;
    if (PluginNamePtr) *PluginNamePtr = "covinput";
    if (Capabilities) *Capabilities = 0;
    return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle h, void *c, ptr_DebugCallback d) { (void)h; (void)c; (void)d; return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginShutdown(void) { return M64ERR_SUCCESS; }
EXPORT int CALL RomOpen(void) { return 1; }
EXPORT void CALL RomClosed(void) {}
EXPORT void CALL InitiateControllers(CONTROL_INFO ControlInfo)
{
    g_controls = ControlInfo.Controls;
    for (int i = 0; i < 4; i++) {
        ControlInfo.Controls[i].Present = covin_present[i];
        ControlInfo.Controls[i].RawData = 0;
        ControlInfo.Controls[i].Plugin = covin_pak[i];
    }
}
EXPORT void CALL GetKeys(int Control, BUTTONS *Keys)
{
    covin_polls++;
    unsigned v = (Control >= 0 && Control < 4) ? covin_pad[Control] : 0;
    Keys->Value = (unsigned short)(v & 0xFFFF);
    Keys->X_AXIS = (int8_t)((v >> 16) & 0xFF);
    Keys->Y_AXIS = (int8_t)((v >> 24) & 0xFF);
}
EXPORT void CALL ControllerCommand(int Control, unsigned char *Command) { (void)Control; (void)Command; }
EXPORT void CALL ReadController(int Control, unsigned char *Command) { (void)Control; (void)Command; }
EXPORT void CALL SDL_KeyDown(int keymod, int keysym) { (void)keymod; (void)keysym; }
EXPORT void CALL SDL_KeyUp(int keymod, int keysym) { (void)keymod; (void)keysym; }

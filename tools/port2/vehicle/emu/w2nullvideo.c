/* w2nullvideo (copy of /tmp/m64ctl/m64nullvideo.c, paths moved to /tmp/m64-w2-vehicle, wave-2 vehicle capture emulator): headless N64 video plugin.
 * Renders nothing. The one behaviorally-important job: rsp-hle sets SP TASKDONE
 * and calls ProcessDList; games that wait for the RDP "full sync" need MI_INTR_DP
 * raised once per dlist (this is what real video plugins do when parsing SYNC_FULL).
 */
#include <stdio.h>
#include <string.h>
#include "m64p_frontend.h"
#include "m64p_plugin.h"
#include "m64p_frontend.h"

static unsigned int *g_mi_intr;
static void (*g_check_interrupts)(void);
static unsigned long g_dlists;
static unsigned char *g_rdram;
static unsigned int *g_vi_origin, *g_vi_width, *g_vi_v_sync, *g_vi_v_start, *g_vi_status_reg, *g_vi_x_scale, *g_vi_y_scale;
static void (*g_render_cb)(int);

EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *PluginType, int *PluginVersion,
                                        int *APIVersion, const char **PluginNamePtr, int *Capabilities)
{
    if (PluginType) *PluginType = M64PLUGIN_GFX;
    if (PluginVersion) *PluginVersion = 0x010000;
    if (APIVersion) *APIVersion = 0x020200;
    if (PluginNamePtr) *PluginNamePtr = "m64nullvideo";
    if (Capabilities) *Capabilities = 0;
    return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle CoreLibHandle, void *Context, ptr_DebugCallback DebugCallback)
{ (void)CoreLibHandle; (void)Context; (void)DebugCallback; return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginShutdown(void) { return M64ERR_SUCCESS; }
EXPORT int CALL RomOpen(void) { return 1; }
EXPORT void CALL RomClosed(void) {}
EXPORT void CALL ChangeWindow(void) {}
EXPORT int CALL InitiateGFX(GFX_INFO Gfx_Info)
{
    g_mi_intr = Gfx_Info.MI_INTR_REG;
    g_check_interrupts = Gfx_Info.CheckInterrupts;
    g_rdram = Gfx_Info.RDRAM;
    g_vi_origin = Gfx_Info.VI_ORIGIN_REG;
    g_vi_width = Gfx_Info.VI_WIDTH_REG;
    g_vi_v_sync = Gfx_Info.VI_V_SYNC_REG;
    g_vi_v_start = Gfx_Info.VI_V_START_REG;
    g_vi_status_reg = Gfx_Info.VI_STATUS_REG;
    g_vi_x_scale = Gfx_Info.VI_X_SCALE_REG;
    g_vi_y_scale = Gfx_Info.VI_Y_SCALE_REG;
    return 1;
}
EXPORT void CALL MoveScreen(int xpos, int ypos) { (void)xpos; (void)ypos; }
EXPORT void CALL ProcessDList(void)
{
    g_dlists++;
    if (g_mi_intr && g_check_interrupts) {
        *g_mi_intr |= 0x20; /* MI_INTR_DP */
        g_check_interrupts();
    }
    if ((g_dlists & 0xFF) == 0) {
        FILE *f = fopen("/tmp/m64-w2-vehicle/vstatus", "w");
        if (f) { fprintf(f, "dlists %lu\n", g_dlists); fclose(f); }
    }
}
EXPORT void CALL ProcessRDPList(void) {}
EXPORT void CALL ShowCFB(void) {}
static unsigned long g_updates;
EXPORT void CALL UpdateScreen(void)
{
    g_updates++;
    if (g_render_cb) g_render_cb(1); /* lets core take screenshots */
    if ((g_updates & 0x3F) == 0) {
        FILE *f = fopen("/tmp/m64-w2-vehicle/ustatus", "w");
        if (f) { fprintf(f, "updates %lu cb %d\n", g_updates, g_render_cb != 0); fclose(f); }
    }
}
EXPORT void CALL ViStatusChanged(void) {}
EXPORT void CALL ViWidthChanged(int width) { (void)width; }
EXPORT void CALL ReadScreen2(void *dest, int *width, int *height, int front)
{
    (void)front;
    int w = g_vi_width ? *g_vi_width : 320;
    if (w < 1) w = 320;
    int h = 240; /* NTSC progressive; menus readable even if hi-res */
    if (width) *width = w;
    if (height) *height = h;
    {
        FILE *f = fopen("/tmp/m64-w2-vehicle/vidbg", "a");
        if (f) {
            fprintf(f, "shot: dest=%p w=%d h=%d origin=%#x vwidth=%#x vsync=%#x vstart=%#x status=%#x xscale=%#x yscale=%#x\n",
                dest, w, h, g_vi_origin ? *g_vi_origin : 0, g_vi_width ? *g_vi_width : 0,
                g_vi_v_sync ? *g_vi_v_sync : 0, g_vi_v_start ? *g_vi_v_start : 0,
                g_vi_status_reg ? *g_vi_status_reg : 0,
                g_vi_x_scale ? *g_vi_x_scale : 0, g_vi_y_scale ? *g_vi_y_scale : 0);
            fclose(f);
        }
    }
    if (!dest || !g_rdram || !g_vi_origin) return;
    unsigned origin = *g_vi_origin & 0x7FFFFFu;
    unsigned char *fb = g_rdram + origin;
    unsigned char *out = (unsigned char *)dest;
    for (int y = 0; y < h; y++) {
        const unsigned short *row = (const unsigned short *)(fb + (size_t)y * w * 2);
        for (int x = 0; x < w; x++) {
            unsigned short px = row[x];
            out[0] = (unsigned char)(((px >> 11) & 0x1F) * 255 / 31);
            out[1] = (unsigned char)(((px >> 6) & 0x1F) * 255 / 31);
            out[2] = (unsigned char)(((px >> 1) & 0x1F) * 255 / 31);
            out += 3;
        }
    }
}
EXPORT void CALL SetRenderingCallback(void (*callback)(int)) { g_render_cb = callback; }
EXPORT void CALL ResizeVideoOutput(int w, int h) { (void)w; (void)h; }
EXPORT void CALL FBRead(unsigned int addr) { (void)addr; }
EXPORT void CALL FBWrite(unsigned int addr, unsigned int size) { (void)addr; (void)size; }
EXPORT void CALL FBGetFrameBufferInfo(void *p) { (void)p; }

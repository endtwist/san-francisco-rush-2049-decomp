/*
 * scene_reset — resets the scene graph counters and root.
 *
 * Resets the scene graph state: zeroes the node count (0x80156990) and four
 * other counters (0x80156CE0, 0x801613AC, 0x80156BAC, 0x801613B4), sets the root
 * chain head 0x8015B254 to -1, calls 0x800A5A40 to set the full-screen view,
 * sets 0x801613B8 to 1.0, clears the u16 at 0x80140618 and points 0x801406B8 at
 * 0x8011EA18.
 *
 * ROM: 0x800A5B3C (116 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_scene_reset(void);

void pp_scene_reset(void)
{
    {
        pp_st_s32(0x80156990u, 0);
        pp_st_s32(0x80156CE0u, 0);
        pp_st_s32(0x801613ACu, 0);
        pp_st_s32(0x80156BACu, 0);
        ST(prim_pool.count, 0);
        ST(g_scene.root, -1);
        viewport_fullscreen_set();
        ST(g_scene.view_scale, 1.0f);
        pp_st_u16(0x80140618u, 0);
        ST(arr_80140640, 6, handle, (s32)0x8011EA18u);
    }
}

PPRet pp_thunk_scene_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_reset();
    return r;
}
const PPPortInfo pp_info_scene_reset = { "scene_reset", 0x800A5B3Cu, "", 'v', 32, pp_thunk_scene_reset, 'g' };

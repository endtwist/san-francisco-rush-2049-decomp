/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : scene_reset
 *   ROM addr : 0x800A5B3C   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A5B3C.c (byte-matched; lock src/blob/func_800A5B3C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/scene_reset.c (see docs/058). */
#include "pp_rt.h"

void pp_scene_reset(void);

/* scene_reset @ 0x800A5B3C: mechanically ported by port.py */
void pp_scene_reset(void)
{
    {
        pp_st_s32(0x80156990u, 0);
        pp_st_s32(0x80156CE0u, 0);
        pp_st_s32(0x801613ACu, 0);
        pp_st_s32(0x80156BACu, 0);
        pp_st_s32(0x801613B4u, 0);
        pp_st_s16(0x8015B254u, -1);
        pp_call_v(0x800A5A40u, "", "viewport_fullscreen_set", 0);
        pp_st_f32(0x801613B8u, 1.0f);
        pp_st_u16(0x80140618u, 0);
        pp_st_s32(0x801406B8u, (s32)0x8011EA18u);
    }
}

PPRet pp_thunk_scene_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_reset();
    return r;
}
const PPPortInfo pp_info_scene_reset = { "scene_reset", 0x800A5B3Cu, "", 'v', 32, pp_thunk_scene_reset, 'g' };

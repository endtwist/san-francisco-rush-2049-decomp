/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : render_mode_select
 *   ROM addr : 0x8008E19C   size: 208 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/render_mode_select.c (byte-matched; lock src/blob/render_mode_select.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/scene_node_link.c (see docs/058). */
#include "pp_rt.h"

void pp_scene_node_link(s16 a, s16 b);

/* render_mode_select @ 0x8008E19C: mechanically ported by port.py */
void pp_scene_node_link(s16 a, s16 b)
{
    {
        if (b < 0)
            {
                if (pp_ld_s16(0x8015B254u) < 0)
                    {
                        pp_st_s16(0x8015B254u, a);
                    }
                else
                    {
                        pp_st_s16(0x8012E700u + (u32)(s32)pp_call_i(0x8008E144u, "i", "scene_node_last_sibling", 1, pp_ai((u32)(s32)pp_ld_s16(0x8015B254u))) * 68u + 24 /*.s24*/, a);
                    }
            }
        else
            {
                if (pp_ld_s16(0x8012E700u + (u32)b * 68u + 22 /*.s22*/) == -1)
                    {
                        pp_st_s16(0x8012E700u + (u32)b * 68u + 22 /*.s22*/, a);
                    }
                else
                    {
                        pp_st_s16(0x8012E700u + (u32)(s32)pp_call_i(0x8008E144u, "i", "scene_node_last_sibling", 1, pp_ai((u32)(s32)pp_ld_s16(0x8012E700u + (u32)b * 68u + 22 /*.s22*/))) * 68u + 24 /*.s24*/, a);
                    }
            }
    }
}

PPRet pp_thunk_scene_node_link(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_link((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_link = { "scene_node_link", 0x8008E19Cu, "ii", 'v', 32, pp_thunk_scene_node_link, 'g' };

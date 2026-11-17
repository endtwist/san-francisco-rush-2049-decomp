/*
 * scene_node_link — appends a scene node to a parent's child chain or to the root chain.
 *
 * Appends scene node `a` to a child chain. With a parent b >= 0 it becomes the
 * last child of b (the first one if b has none). With b < 0 it goes at the end
 * of the root chain whose first node index is the s16 at 0x8015B254. The end of
 * a chain is found with scene_node_last_sibling.
 *
 * ROM: 0x8008E19C (208 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_link(s16 a, s16 b);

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

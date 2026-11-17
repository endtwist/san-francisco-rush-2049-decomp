/*
 * scene_node_show — clears the hidden bits of a scene node, and optionally of its children and siblings.
 *
 * Clears the hidden bits of a scene node; the counterpart of scene_node_hide.
 * Node `a`, mode and mask `v`; the bits cleared are `(v << 8) | 0x80000000`:
 *   mode 0  this node only;
 *   mode 1  this node and its child chain (the children are walked with mode 2);
 *   mode 2  this node, its children and then its siblings, until the chain ends.
 * The original has a third `mode == 0` branch that can never run (it would clear
 * bit 31 and set `v << 8`); it is kept as it is. Other modes do nothing.
 *
 * ROM: 0x8008B0D8 (404 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_show(s32 a, s32 mode, u32 v);

void pp_scene_node_show(s32 a, s32 mode, u32 v)
{
    {
        s32 t;
        s32 c;
        if (mode == 1)
            {
                t = (s32)pp_ld_u32(0x8012E700u + (u32)(s16)a * 68u + 0 /*.flags*/);
                pp_st_u32(0x8012E700u + (u32)a * 68u + 0 /*.flags*/, (u32)t & ~((v << 8) | 2147483648u));
                if (a < 0)
                    ;
                t = pp_ld_s16(0x8012E700u + (u32)a * 68u + 22 /*.child*/);
                if (t != -1)
                    pp_scene_node_show(t, 2, v);
            }
        else
            if (mode == 0)
                {
                    t = (s32)pp_ld_u32(0x8012E700u + (u32)(s16)a * 68u + 0 /*.flags*/);
                    pp_st_u32(0x8012E700u + (u32)a * 68u + 0 /*.flags*/, (u32)t & ~((v << 8) | 2147483648u));
                }
            else
                if (mode == 0)
                    {
                        t = (s32)pp_ld_u32(0x8012E700u + (u32)(s16)a * 68u + 0 /*.flags*/);
                        pp_st_u32(0x8012E700u + (u32)a * 68u + 0 /*.flags*/, (u32)(t & 2147483647) | (v << 8));
                    }
                else
                    if (mode == 2)
                        {
                            do
                                {
                                    t = (s32)pp_ld_u32(0x8012E700u + (u32)(s16)a * 68u + 0 /*.flags*/);
                                    pp_st_u32(0x8012E700u + (u32)a * 68u + 0 /*.flags*/, (u32)t & ~((v << 8) | 2147483648u));
                                    if (a < 0)
                                        ;
                                    c = pp_ld_s16(0x8012E700u + (u32)a * 68u + 22 /*.child*/);
                                    if (c != -1)
                                        pp_scene_node_show(c, 2, v);
                                    a = pp_ld_s16(0x8012E700u + (u32)a * 68u + 24 /*.sibling*/);
                                }
                            while (a != -1);
                        }
    }
}

PPRet pp_thunk_scene_node_show(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_show((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_show = { "scene_node_show", 0x8008B0D8u, "iii", 'v', 32, pp_thunk_scene_node_show, 'g' };

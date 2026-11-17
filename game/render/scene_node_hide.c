/*
 * scene_node_hide — sets the hidden bits of a scene node, and optionally of its children and siblings.
 *
 * Sets the hidden bits of a scene node. Nodes are 68-byte records in the table at
 * 0x8012E700; flags is the first word, child is s16 +22, sibling is s16 +24
 * (-1 ends a chain). Node `a`, mode and mask `v`:
 *   mode 0  sets bit 31 (hidden everywhere) on this node only;
 *   mode 1  sets the per-view bits `v << 8` on this node only;
 *   mode 2  sets `v << 8` on this node and hides its whole child chain (mode 3);
 *   mode 3  sets `v << 8` on this node, recurses into its children and goes on
 *           to its siblings until the chain ends.
 * Other mode values do nothing.
 *
 * ROM: 0x8008AE8C (372 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_hide(s32 a, s32 mode, u32 v);

void pp_scene_node_hide(s32 a, s32 mode, u32 v)
{
    {
        s32 t;
        s32 c;
        if (mode == 2)
            {
                t = (s32)pp_ld_u32(0x8012E700u + (u32)(s16)a * 68u + 0 /*.flags*/);
                pp_st_u32(0x8012E700u + (u32)a * 68u + 0 /*.flags*/, (u32)t | (v << 8));
                if (a < 0)
                    ;
                t = pp_ld_s16(0x8012E700u + (u32)a * 68u + 22 /*.child*/);
                if (t != -1)
                    pp_scene_node_hide(t, 3, v);
            }
        else
            if (mode == 0)
                {
                    t = (s32)pp_ld_u32(0x8012E700u + (u32)(s16)a * 68u + 0 /*.flags*/);
                    pp_st_u32(0x8012E700u + (u32)a * 68u + 0 /*.flags*/, (u32)t | 2147483648u);
                }
            else
                if (mode == 1)
                    {
                        t = (s32)pp_ld_u32(0x8012E700u + (u32)(s16)a * 68u + 0 /*.flags*/);
                        pp_st_u32(0x8012E700u + (u32)a * 68u + 0 /*.flags*/, (u32)t | (v << 8));
                    }
                else
                    if (mode == 3)
                        {
                            do
                                {
                                    t = (s32)pp_ld_u32(0x8012E700u + (u32)(s16)a * 68u + 0 /*.flags*/);
                                    pp_st_u32(0x8012E700u + (u32)a * 68u + 0 /*.flags*/, (u32)t | (v << 8));
                                    if (a < 0)
                                        ;
                                    c = pp_ld_s16(0x8012E700u + (u32)a * 68u + 22 /*.child*/);
                                    if (c != -1)
                                        pp_scene_node_hide(c, 3, v);
                                    a = pp_ld_s16(0x8012E700u + (u32)a * 68u + 24 /*.sibling*/);
                                }
                            while (a != -1);
                        }
    }
}

PPRet pp_thunk_scene_node_hide(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_hide((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_hide = { "scene_node_hide", 0x8008AE8Cu, "iii", 'v', 32, pp_thunk_scene_node_hide, 'g' };

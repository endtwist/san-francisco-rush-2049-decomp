/*
 * scene_node_tex_set — sets one or all of a scene node's texture words.
 *
 * Sets a texture word of scene node `arg0`. With `arg2` < 0 the value `arg1` is
 * stored in all four words at +0x20..+0x2C of the node; otherwise only in word
 * number `arg2` of that block.
 *
 * ROM: 0x8008D870 (104 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_tex_set(s16 arg0, s32 arg1, s32 arg2);

void pp_scene_node_tex_set(s16 arg0, s32 arg1, s32 arg2)
{
    {
        u32 temp_v0;
        u32 new_var;
        if (arg2 < 0)
            {
                new_var = 0x8012E700u;
                temp_v0 = (u32)(arg0 * 68) * 1u + new_var;
                pp_st_s32(temp_v0 + 32 * 1u, arg1);
                pp_st_s32(temp_v0 + 36 * 1u, arg1);
                new_var = temp_v0;
                pp_st_s32(new_var + 40 * 1u, arg1);
                pp_st_s32(temp_v0 + 44 * 1u, arg1);
                return;
                do
                    {
                    }
                while (0);
            }
        pp_st_s32(0x8012E720u + (u32)(arg0 * 68 + arg2 * 4) * 1u, arg1);
    }
}

PPRet pp_thunk_scene_node_tex_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_tex_set((s16)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_tex_set = { "scene_node_tex_set", 0x8008D870u, "iii", 'v', 32, pp_thunk_scene_node_tex_set, 'g' };

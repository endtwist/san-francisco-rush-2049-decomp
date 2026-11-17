/*
 * scene_node_fields_1a_1c_set — sets two data fields of a scene node.
 *
 * Stores a halfword at offset 0x1A and a word at offset 0x1C of scene node
 * index (68-byte records at 0x8012E700).
 *
 * ROM: 0x800A79B8 (36 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_fields_1a_1c_set(s32 index, s32 halfword, u32 word);

void pp_scene_node_fields_1a_1c_set(s32 index, s32 halfword, u32 word)
{
    {
        u32 r = 0x8012E700u + (u32)index * 68u;
        pp_st_s16(r + 26 /*.field1A*/, (s16)halfword);
        pp_st_u32(r + 28 /*.field1C*/, word);
    }
}

PPRet pp_thunk_scene_node_fields_1a_1c_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_fields_1a_1c_set((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_fields_1a_1c_set = { "scene_node_fields_1a_1c_set", 0x800A79B8u, "iii", 'v', 32, pp_thunk_scene_node_fields_1a_1c_set, 'g' };

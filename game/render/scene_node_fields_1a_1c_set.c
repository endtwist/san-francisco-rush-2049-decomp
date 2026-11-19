/*
 * scene_node_fields_1a_1c_set — sets two data fields of a scene node.
 *
 * Stores a halfword at offset 0x1A and a word at offset 0x1C of scene node
 * index (68-byte records at 0x8012E700).
 *
 * ROM: 0x800A79B8 (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void scene_node_fields_1a_1c_set(s32 index, s32 halfword, u32 word);

void scene_node_fields_1a_1c_set(s32 index, s32 halfword, u32 word)
{
    ModelRec *node = &NAT_AT(models, index);

    node->raw_1A = (s16)halfword;
    node->w28_1C[0] = (s32)word;
}

PPRet pp_thunk_scene_node_fields_1a_1c_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    scene_node_fields_1a_1c_set((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_fields_1a_1c_set = { "scene_node_fields_1a_1c_set", 0x800A79B8u, "iii", 'v', 32, pp_thunk_scene_node_fields_1a_1c_set, 'g' };

/*
 * scene_node_create_owned -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * A node made with column -1 holds the fixed identity transform c_identity, a root of the model at the address of the ROM's identity matrix, so the
 * node's object word exports as the address the original stored.
 */
#include "../tools/native/harness/n64_thunk.h"

s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);

static PPRet dc_thunk_scene_node_create_owned(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    r.i = (u32)scene_node_create_owned((s32)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (s32)a[3].v.i, (s16)a[4].v.i, (s16)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo dc_info_scene_node_create_owned = { "scene_node_create_owned", 0x800AF5E0u, "iiiiiii", 'i', 32, dc_thunk_scene_node_create_owned, 'g' };

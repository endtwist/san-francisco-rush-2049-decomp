/*
 * scene_node_create_owned — creates a scene node with its owner chosen from the arguments.
 *
 * Arguments are id, layer, parent, flags, row, col and dynamic. The owner is a
 * freshly allocated transform (xform_alloc) when dynamic is nonzero; otherwise, if
 * col is -1, the fixed owner at 0x8011418C (and flag bit 128 is set); otherwise the
 * pointer from the table at 0x803B9AA0 indexed by (row / 13) * 12 + col. It then
 * returns scene_node_create(id, owner, parent, ((layer << 8) ^ 0xF00) | flags),
 * the new node index. Callers store the result as a node handle.
 *
 * ROM: 0x800AF5E0 (176 bytes)
 *
 * Native: the owner is a transform handle (a transform is allocated by xform_alloc, the fixed one is c_identity, the table
 * holds the transforms of the model slots) that is handed to scene_node_create without being looked into, so it stays an opaque
 * handle until scene_node_create is converted and takes the transform itself.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef scene_node_create
s32 scene_node_create(s32 id, u32 object, s16 parent, s32 flags);

#undef scene_node_create_owned   /* rom_calls.h names every ROM function as a call macro; this file defines it */

s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);

/* Entry `index` of the table of owners, 4 rows of 12 transform handles. The model keeps column 0 of each row in arr_803B9AA0 and
 * columns 1..11 in the arrays of unk_803B9A8E that overlap the table. */
static u32 owner_table(s32 index)
{
    s32 r = NAT_IDX(index, 48) / 12;
    s32 c = index % 12;
    if (c == 0) {
        return arr_803B9AA0[r].unk_0;
    }
    switch (r) {
    case 0: return (u32)unk_803B9A8E.unk_16[c - 1];
    case 1: return (u32)unk_803B9A8E.unk_46[c - 1];
    case 2: return (u32)unk_803B9A8E.unk_76[c - 1];
    default: return (u32)unk_803B9A8E.unk_A6[c - 1];
    }
}

/* scene_node_create_owned @ 0x800AF5E0 */
s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic)
{
    u32 owner;
    if (dynamic != 0) {
        owner = xform_alloc();
    } else if (col == -1) {
        owner = nat_map_n64(&c_identity[0]);
        flags = flags | 128;
    } else {
        owner = owner_table((row / 13) * 12 + col);
    }
    return scene_node_create(id, owner, parent, ((layer << 8) ^ 3840) | flags);
}

PPRet pp_thunk_scene_node_create_owned(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)scene_node_create_owned((s32)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (s32)a[3].v.i, (s16)a[4].v.i, (s16)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_create_owned = { "scene_node_create_owned", 0x800AF5E0u, "iiiiiii", 'i', 32, pp_thunk_scene_node_create_owned, 'o' };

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
 * Native: the owner is a transform (Xform): a record of the pool (pp_xform_alloc), the fixed identity transform (the ROM's identity matrix
 * with a zero position, one record shared by every node that uses it) or the record a table word names (the model keeps the table as address
 * words of the transforms of the model slots). scene_node_create takes the transform by pointer.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
s32 scene_node_create(s32 id, void *object, s16 parent, s32 flags);
Xform *pp_xform_alloc(void);   /* render/xform_alloc.c */


s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);

/* the fixed owner: the identity matrix and a zero position (the ROM's table at 0x8011418C) */
static Xform identity_xform = { { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f }, 0.0f, 0.0f, 0.0f };

/* Entry `index` of the table of owners, 4 rows of 12 transforms. The model keeps column 0 of each row in arr_803B9AA0 and
 * columns 1..11 in the arrays of unk_803B9A8E that overlap the table; an entry is the address word of its transform. */
static Xform *owner_table(s32 index)
{
    s32 r = NAT_IDX(index, 48) / 12;
    s32 c = index % 12;
    u32 word;

    if (c == 0) {
        word = arr_803B9AA0[r].unk_0;
    } else {
        switch (r) {
        case 0: word = (u32)unk_803B9A8E.unk_16[c - 1]; break;
        case 1: word = (u32)unk_803B9A8E.unk_46[c - 1]; break;
        case 2: word = (u32)unk_803B9A8E.unk_76[c - 1]; break;
        default: word = (u32)unk_803B9A8E.unk_A6[c - 1]; break;
        }
    }
    return (Xform *)nat_map_host(word);
}

/* scene_node_create_owned @ 0x800AF5E0 */
s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic)
{
    Xform *owner;
    if (dynamic != 0) {
        owner = pp_xform_alloc();
    } else if (col == -1) {
        owner = &identity_xform;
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

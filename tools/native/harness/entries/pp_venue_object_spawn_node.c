/*
 * pp_venue_object_spawn_node -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The original takes one record address (rec), the parent, a position address, a source flag (src), the index, the place and the other flag.
 * The native function takes the record as the one of two typed pointers: the model node when src is set (the placement is a ModelNode), the
 * placement scene (AnimScene) otherwise. The position is three floats the caller holds.
 */
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"

s32 pp_venue_object_spawn_node(AnimScene *scene, ModelNode *model, s16 parent, const f32 *pos, s8 index, s32 place, s32 other);

static PPRet dc_thunk_pp_venue_object_spawn_node(const PPArg *a)
{
    PPRet r;
    AnimScene *scene;
    ModelNode *model;

    memset(&r, 0, sizeof r);
    dc_begin();
    scene = a[3].v.i == 0 ? (AnimScene *)(a[0].v.i ? nat_obj_at(NAT_SID_AnimScene, a[0].v.i) : NULL) : NULL;
    model = a[3].v.i != 0 ? (ModelNode *)(a[0].v.i ? nat_obj_at(NAT_SID_ModelNode, a[0].v.i) : NULL) : NULL;
    dc_want(a[2].v.i, 4, 3, 0, -1);
    dc_commit();
    r.i = (u32)pp_venue_object_spawn_node(scene, model, (s16)a[1].v.i, (const f32 *)dc_get(0), (s8)a[4].v.i, (s32)a[5].v.i, (s32)a[6].v.i);
    dc_end();
    return r;
}
const PPPortInfo dc_info_pp_venue_object_spawn_node = { "venue_object_spawn_node", 0x800ABCC8u, "iiiiiii", 'i', 32, dc_thunk_pp_venue_object_spawn_node, 'g' };

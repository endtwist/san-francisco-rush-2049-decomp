/*
 * trk_scenery_cull — marks which scenery scene nodes are drawn from the camera position.
 *
 * Walks the chain of road-stretch boxes (scene_boxes, linked by next) and takes the box whose centre the position lies around (x and z
 * inside the box, y above its floor): the closest one by distance in the ground plane, plus the height above the floor when the
 * position is above three quarters of the box height. The chosen stretch picks one 128-bit row of the per-track scenery masks (the row
 * with every bit set when no box matches); bit i of the row says that scenery node i of the track is drawn. Each scenery node of the
 * track (scenery_node_count[track] nodes from scenery_first) gets or loses the hidden flag (bit 31 of its flag word): drawn when its
 * mask bit is set or force_all is nonzero, unless the scenery switch is off. Returns the chosen stretch (-1 for none); the ROM
 * routine returns nothing, the value is for diagnostics and the tests.
 *
 * The ROM picks the mask table of a track through a jump table of code addresses; here a table of the first row of each track's
 * masks. A track index of 19 or more with a matching box left the ROM reading an uninitialised stack slot; it returns the stretch
 * without touching the nodes (the sessions never reach it). rdl_scenery_cull_hook lets the host app widen the cull for wide views.
 *
 * ROM: 0x8009EBC0 (1176 bytes)
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_view.h"

#define SCENERY_TRACKS 19                   /* the tracks that have a mask table */
#define SCENERY_NODE_HIDDEN 0x80000000u     /* flag word of a node: not drawn by the scenery mask */
#define SCENERY_ROW_WORDS 4                 /* a mask row: 128 bits */

s32 trk_scenery_cull(s32 vp, const f32 *pos, s32 force_all);
s32 trk_scenery_cull_host(s32 vp, const f32 *pos);

int (*rdl_scenery_cull_hook)(int vp, const float eye[3], int rom_force_all);

/* the first mask row of each track in scenery_masks */
static const u16 mask_first_row[SCENERY_TRACKS] = {
    0, 117, 234, 351, 472, 575, 697, 698, 699, 700, 701, 715, 716, 717, 718, 719, 720, 721, 722
};

/* the road box `index` of the chain behind scene_boxes: a ModelNode record (104 bytes) made at its N64 address */
static ModelNode *box_at(s32 index)
{
    return (ModelNode *)nat_obj_at(NAT_SID_ModelNode, scene_boxes + (u32)index * 104u);
}

/* the box that holds the position closest to it: its ordinal in the chain, -1 when none does */
static s32 stretch_find(const f32 *pos)
{
    const ModelNode *box = box_at(0);
    s32 best = -1;
    s32 counter = 0;
    f32 best_score = 0.0f;

    for (;;) {
        f32 dx = pos[0] - box->pos[0];
        f32 dy = pos[1] - box->pos[1];
        f32 dz = pos[2] - box->pos[2];

        if (box->minimum[0] <= dx && dx <= box->maximum[0] && box->minimum[1] <= dy && box->minimum[2] <= dz && dz <= box->maximum[2]) {
            f32 ground = sqrtf(dz * dz + dx * dx);
            f32 score = ground;

            if (box->maximum[1] * 0.75f < dy)
                score = ground + (dy - box->minimum[1]);
            if (best < 0 || score < best_score) {
                best = counter;
                best_score = score;
            }
        }
        if (box->sibling < 0)
            break;
        counter++;
        box = box_at(box->sibling);
    }
    return best;
}

s32 trk_scenery_cull(s32 vp, const f32 *pos, s32 force_all)
{
    s32 best;
    s32 track;
    s32 count;
    s32 first_row;
    s32 i;
    u32 bits = 1;

    (void)vp;
    if (scene_boxes == 0)
        return -1;
    best = stretch_find(pos);
    track = track_index;
    if (best >= 0) {
        if (track < 0 || track >= SCENERY_TRACKS)
            return best;
        first_row = mask_first_row[track] + best;
    } else {
        first_row = -1;
    }
    count = NAT_AT(scenery_node_count, track);
    if (count <= 0)
        return best;
    for (i = 0; i < count; i++) {
        ModelRec *node = &NAT_AT(models, scenery_first + i);
        u32 word;

        if (i != 0 && (i & 0x1F) == 0)
            bits = 1;
        if (first_row < 0)
            word = NAT_AT(scenery_mask_none, i >> 5);
        else
            word = NAT_AT(scenery_masks, first_row * SCENERY_ROW_WORDS + (i >> 5));
        if (((word & bits) || force_all) && scenery_off.scenery_disabled == 0)
            node->flags &= ~SCENERY_NODE_HIDDEN;
        else
            node->flags |= SCENERY_NODE_HIDDEN;
        bits <<= 1;
    }
    return best;
}

/* the cull the frame build asks for: the host app's hook when it is set, else the ROM's (force_all 0) */
s32 trk_scenery_cull_host(s32 vp, const f32 *pos)
{
    if (rdl_scenery_cull_hook)
        return rdl_scenery_cull_hook(vp, pos, 0);
    return trk_scenery_cull(vp, pos, 0);
}

PPRet pp_thunk_trk_scenery_cull(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 eye[3];

    nat_f32_in(eye, a[1].v.i, 3);
    if (rdl_scenery_cull_hook)
        r.i = (u32)rdl_scenery_cull_hook((int)a[0].v.i, eye, (int)a[2].v.i);
    else
        r.i = (u32)trk_scenery_cull((s32)a[0].v.i, eye, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_trk_scenery_cull = { "trk_scenery_cull", 0x8009EBC0u, "iii", 'v', 32, pp_thunk_trk_scenery_cull, 'h' };

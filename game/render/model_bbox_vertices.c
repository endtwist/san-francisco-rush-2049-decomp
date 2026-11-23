/*
 * model_bbox_vertices — writes a bounding box as eight vertices.
 *
 * Appends the eight corners of the box from `min` to `max` (float triples) to
 * the bounding-box vertex pool starting at its slot counter, each coordinate
 * multiplied by 16 and stored as an s16. ORs ((slot << 3) | 7) into the second
 * flag word of scene node `idx`, advances the slot counter by 8 and raises the
 * high-water mark.
 *
 * ROM: 0x800A7E10 (704 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"
#include "thunk_words.h"

void model_bbox_vertices(const f32 *min, const f32 *max, s16 node);

/* Appends the eight corners of the box min..max (x, y, z each) to the bounding-box vertex pool, coordinates times 16 as s16 (corner k takes the
 * maximum for x when bit 2 of k is set, for y with bit 1, for z with bit 0), marks `node` with the first slot (slot << 3 | 7 in its second flag
 * word) and moves the pool's slot counter on by 8, raising its high-water mark. */
void model_bbox_vertices(const f32 *min, const f32 *max, s16 node)
{
    s32 slot = scene_misc_state.bbox_slot_count;
    s32 k;

    SCENE_NODE(node).lights |= (u32)((slot << 3) | 7);
    scene_misc_state.bbox_slot_count = slot + 8;
    if (scene_misc_state.bbox_slot_high_water < scene_misc_state.bbox_slot_count)
        scene_misc_state.bbox_slot_high_water = scene_misc_state.bbox_slot_count;
    for (k = 0; k < 8; k++) {
        s16 *corner = NAT_AT(bbox_vertices, slot + k).pos16;

        corner[0] = pp_f2i_s16(((k & 4) ? max[0] : min[0]) * 16.0f);
        corner[1] = pp_f2i_s16(((k & 2) ? max[1] : min[1]) * 16.0f);
        corner[2] = pp_f2i_s16(((k & 1) ? max[2] : min[2]) * 16.0f);
    }
}

PPRet pp_thunk_model_bbox_vertices(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    ThunkWords lo, hi;

    model_bbox_vertices((const f32 *)thunk_words_load(&lo, a[0].v.i, 3), (const f32 *)thunk_words_load(&hi, a[1].v.i, 3), (s16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_model_bbox_vertices = { "model_bbox_vertices", 0x800A7E10u, "iii", 'v', 32, pp_thunk_model_bbox_vertices, 'g' };

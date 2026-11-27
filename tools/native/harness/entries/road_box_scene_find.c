/*
 * road_box_scene_find -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "../tools/native/harness/nat_thunk_b6.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_u6.h"

s32 road_box_scene_find(const SceneBoxV *box, const f32 *position);

static PPRet dc_thunk_road_box_scene_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        SceneBoxV *boxes = nt_scene_boxes_gather(4096);
        f32 position[3] = { nt_get_f32(a[0].v.i), nt_get_f32(a[0].v.i + 4), nt_get_f32(a[0].v.i + 8) };

        r.i = (u32)road_box_scene_find(boxes, position);
        nt_scene_boxes_free(boxes);
    }
    return r;
}
const PPPortInfo dc_info_road_box_scene_find = { "road_box_scene_find", 0x800AB53Cu, "i", 'i', 32, dc_thunk_road_box_scene_find, 'g' };
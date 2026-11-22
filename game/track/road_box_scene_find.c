/*
 * road_box_scene_find — finds the scene node of the road box that contains a position.
 *
 * Walks the chain of road boxes starting at the first box of the loaded track.
 * The position is taken relative to each box's origin and compared with its
 * minimum and maximum (x and z against both, y against the minimum only); the
 * first box that contains it is passed to scene_find_by_name and that result
 * returned. Returns -1 if no box contains the position.
 *
 * The box chain is a typed parameter (the registry thunk gathers it from the loaded track).
 *
 * ROM: 0x800AB53C (252 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_u6.h"
s16 scene_find_by_name(const char *name);

s32 road_box_scene_find(const SceneBoxV *box, const f32 *position);

s32 road_box_scene_find(const SceneBoxV *box, const f32 *position)
{
    for (; box != NULL; box = box->next) {
        f32 rel[3];
        s32 i;

        for (i = 0; i < 3; i++)
            rel[i] = position[i] - box->origin[i];
        if (box->minimum[0] <= rel[0] && rel[0] <= box->maximum[0] && box->minimum[1] <= rel[1] && box->minimum[2] <= rel[2] &&
            rel[2] <= box->maximum[2])
            return scene_find_by_name((const char *)nat_map_host(box->n64));
    }
    return -1;
}

PPRet pp_thunk_road_box_scene_find(const PPArg *a)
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
const PPPortInfo pp_info_road_box_scene_find = { "road_box_scene_find", 0x800AB53Cu, "i", 'i', 32, pp_thunk_road_box_scene_find, 'g' };

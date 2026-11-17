/*
 * road_box_scene_find — finds the scene node of the road box that contains a position.
 *
 * Walks the chain of 104-byte boxes starting at *0x80149B80 (next index at
 * +68). The position is taken relative to each box's origin (+52) and compared
 * with its minimum (+80) and maximum (+92); the first box that contains it is
 * passed to scene_find_by_name and that result returned. Returns -1 if no box
 * contains the position.
 *
 * ROM: 0x800AB53C (252 bytes)
 */
#include "pp_rt.h"

s32 pp_road_box_scene_find(u32 position);

/* road_box_scene_find @ 0x800AB53C */
s32 pp_road_box_scene_find(u32 position)
{
    PP_FRAME(_fp, 16);
    {
        u32 base = pp_ld_u32(0x80149B80u);
        u32 box = base;
        s32 next;
        for (; ; )
            {
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(position + 0 * 4u) - pp_ld_f32(box + 52 /*Box104.origin*/ + 0 * 4u));
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(position + 1 * 4u) - pp_ld_f32(box + 52 /*Box104.origin*/ + 1 * 4u));
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(position + 2 * 4u) - pp_ld_f32(box + 52 /*Box104.origin*/ + 2 * 4u));
                if (pp_ld_f32(box + 80 /*Box104.minimum*/ + 0 * 4u) <= pp_ld_f32(_fp + 0 + 0 * 4u) && pp_ld_f32(_fp + 0 + 0 * 4u) <= pp_ld_f32(box + 92 /*Box104.maximum*/ + 0 * 4u) && pp_ld_f32(box + 80 /*Box104.minimum*/ + 1 * 4u) <= pp_ld_f32(_fp + 0 + 1 * 4u) && pp_ld_f32(box + 80 /*Box104.minimum*/ + 2 * 4u) <= pp_ld_f32(_fp + 0 + 2 * 4u) && pp_ld_f32(_fp + 0 + 2 * 4u) <= pp_ld_f32(box + 92 /*Box104.maximum*/ + 2 * 4u))
                    return (s32)pp_call_i(0x800A7C9Cu, "i", "scene_find_by_name", 1, pp_ai(box));
                next = pp_ld_s16(box + 68 /*Box104.next*/);
                if (next < 0)
                    break;
                box = base + (u32)next * 104u;
            }
        return -1;
    }
}

PPRet pp_thunk_road_box_scene_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_road_box_scene_find(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_road_box_scene_find = { "road_box_scene_find", 0x800AB53Cu, "i", 'i', 32, pp_thunk_road_box_scene_find, 'g' };

/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : road_box_scene_find
 *   ROM addr : 0x800AB53C   size: 252 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800AB53C.c (byte-matched; lock src/blob/func_800AB53C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/road_box_scene_find.c (see docs/058). */
#include "pp_rt.h"

s32 pp_road_box_scene_find(u32 position);

/* road_box_scene_find @ 0x800AB53C: mechanically ported by port.py */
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

/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : coll_quad_find
 *   ROM addr : 0x800ACA9C   size: 216 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/race_frame_edge_near/group.c (byte-matched; lock src/blob/groups/race_frame_edge_near/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/coll_quad_find.c (see docs/058). */
#include "pp_rt.h"

u32 pp_coll_quad_find(u32 n, s16 x, s16 y, u32 out);

/* coll_quad_find @ 0x800ACA9C: mechanically ported by port.py */
u32 pp_coll_quad_find(u32 n, s16 x, s16 y, u32 out)
{
    {
        s16 outside;
        if (n == 0)
            {
                n = pp_ld_u32(0x80124EECu);
            }
        while (1)
            {
                outside = (s16)(x >= pp_ld_s16(n + 6 /*QNode.x1*/) || x < pp_ld_s16(n + 4 /*QNode.x0*/) || y >= pp_ld_s16(n + 10 /*QNode.y1*/) || y < pp_ld_s16(n + 8 /*QNode.y0*/));
                if (!outside)
                    break;
                if (pp_ld_s16(n + 0 /*QNode.next*/) == -1)
                    {
                        return 0;
                    }
                n = pp_ld_u32(0x80124EECu) + (u32)pp_ld_s16(n + 0 /*QNode.next*/) * 20u;
            }
        return pp_call_i(0x800AC9BCu, "iiii", "trk_grid_descend", 4, pp_ai(n), pp_ai((u32)x), pp_ai((u32)y), pp_ai(out));
    }
}

PPRet pp_thunk_coll_quad_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_coll_quad_find(a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_coll_quad_find = { "coll_quad_find", 0x800ACA9Cu, "iiii", 'i', 32, pp_thunk_coll_quad_find, 'g' };

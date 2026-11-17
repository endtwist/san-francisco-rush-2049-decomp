/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : trk_grid_descend
 *   ROM addr : 0x800AC9BC   size: 224 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/race_frame_edge_near/group.c — CONTEXT definition of group src/blob/groups/race_frame_edge_near/group.json, NOT byte-matched
 *              (tools/port/data/context_ports.txt; ROM equivalence = oracle evidence only)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/trk_grid_descend.c (see docs/058). */
#include "pp_rt.h"

u32 pp_trk_grid_descend(u32 n, s16 x, s16 y, u32 out);

/* trk_grid_descend @ 0x800AC9BC: mechanically ported by port.py */
u32 pp_trk_grid_descend(u32 n, s16 x, s16 y, u32 out)
{
    {
        s16 q;
        for (; ; )
            {
                q = 1;
                if (x < pp_div_s32(pp_ld_s16(n + 4 /*QNode.x0*/) + pp_ld_s16(n + 6 /*QNode.x1*/), 2))
                    q = 0;
                if (y < pp_div_s32(pp_ld_s16(n + 8 /*QNode.y0*/) + pp_ld_s16(n + 10 /*QNode.y1*/), 2))
                    q = (s16)(q + 2);
                if (!(pp_ld_u8(n + 3 /*QNode.mask*/) & (1 << (q & 31))))
                    break;
                n = pp_ld_u32(0x80124EECu) + pp_ld_u16(n + 12 /*QNode.child*/ + (u32)q * 2u) * 20u;
                if (n == pp_ld_u32(0x80124EECu))
                    return 0;
            }
        pp_st_s16(out, q);
        return n;
    }
}

PPRet pp_thunk_trk_grid_descend(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_trk_grid_descend(a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_trk_grid_descend = { "trk_grid_descend", 0x800AC9BCu, "iiii", 'i', 32, pp_thunk_trk_grid_descend, 'g' };

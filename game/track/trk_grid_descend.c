/*
 * trk_grid_descend — walks down the collision quadtree to the leaf under a point.
 *
 * At each 20-byte node (table at 0x80124EEC) it picks the quadrant of (x, y)
 * relative to the node's rectangle centre (bit 0: right half, bit 1: lower
 * half) and, while the node's mask (+3) has that quadrant's bit set, moves to
 * the child (+12, a u16 per quadrant). It stores the last quadrant in *out and
 * returns the leaf node, or 0 when it reaches the root again.
 *
 * ROM: 0x800AC9BC (224 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_trk_grid_descend(u32 n, s16 x, s16 y, u32 out);

/* trk_grid_descend @ 0x800AC9BC */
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
                n = LD(g_grid_base) + pp_ld_u16(n + 12 /*QNode.child*/ + (u32)q * 2u) * 20u;
                if (n == LD(g_grid_base))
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

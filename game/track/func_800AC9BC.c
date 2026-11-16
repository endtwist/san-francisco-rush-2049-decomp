/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AC9BC
 *   ROM addr : 0x800AC9BC   size: 224 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/func_800AD4C8/group.c — CONTEXT definition of group src/blob/groups/func_800AD4C8/group.json, NOT byte-matched
 *              (tools/port/data/context_ports.txt; ROM equivalence = oracle evidence only)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AC9BC.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800AC9BC(u32 n, s16 x, s16 y, u32 out);

/* func_800AC9BC @ 0x800AC9BC: mechanically ported by port.py */
u32 pp_func_800AC9BC(u32 n, s16 x, s16 y, u32 out)
{
    {
        s16 q;
        for (; ; )
            {
                (q = (s16)(((s16)(1))));
                if ((((s32)(x)) < pp_div_s32(((((s32)(pp_ld_s16((n + 4 /*QNode.x0*/)))) + ((s32)(pp_ld_s16((n + 6 /*QNode.x1*/)))))), 2)))
                    (q = (s16)(((s16)(0))));
                if ((((s32)(y)) < pp_div_s32(((((s32)(pp_ld_s16((n + 8 /*QNode.y0*/)))) + ((s32)(pp_ld_s16((n + 10 /*QNode.y1*/)))))), 2)))
                    (q = (s16)((s32)q + (s32)(2)));
                if ((!((((s32)(pp_ld_u8((n + 3 /*QNode.mask*/)))) & ((1 << ((((s32)(q))) & 31)))))))
                    break;
                (n = (u32)((pp_ld_u32(0x80124EECu) + (u32)(pp_ld_u16(((n + 12 /*QNode.child*/) + (u32)(q) * 2u))) * 20u)));
                if ((n == pp_ld_u32(0x80124EECu)))
                    return ((u32)(0));
            }
        pp_st_s16(out, q);
        return ((u32)(n));
    }
}

PPRet pp_thunk_func_800AC9BC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800AC9BC((u32)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800AC9BC = { "func_800AC9BC", 0x800AC9BCu, "iiii", 'i', 32, pp_thunk_func_800AC9BC, 'g' };

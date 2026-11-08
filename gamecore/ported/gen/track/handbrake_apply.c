/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : handbrake_apply
 *   ROM addr : 0x800ACA9C   size: 216 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/func_800AD4C8/group.c (byte-matched; lock src/blob/groups/func_800AD4C8/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/handbrake_apply.c (see docs/058). */
#include "pp_rt.h"

u32 pp_handbrake_apply(u32 n, s16 x, s16 y, u32 out);

/* handbrake_apply @ 0x800ACA9C: mechanically ported by port.py */
u32 pp_handbrake_apply(u32 n, s16 x, s16 y, u32 out)
{
    {
        s16 outside;
        if ((n == ((u32)(0))))
            {
                (n = (u32)(pp_ld_u32(0x80124EECu)));
            }
        while (1)
            {
                (outside = (s16)(((s16)((((((((s32)(x)) >= ((s32)(pp_ld_s16((n + 6 /*QNode.x1*/))))) || (((s32)(x)) < ((s32)(pp_ld_s16((n + 4 /*QNode.x0*/)))))) || (((s32)(y)) >= ((s32)(pp_ld_s16((n + 10 /*QNode.y1*/)))))) || (((s32)(y)) < ((s32)(pp_ld_s16((n + 8 /*QNode.y0*/)))))))))));
                if ((!outside))
                    break;
                if ((((s32)(pp_ld_s16((n + 0 /*QNode.next*/)))) == (-1)))
                    {
                        return ((u32)(0));
                    }
                (n = (u32)((pp_ld_u32(0x80124EECu) + (u32)(pp_ld_s16((n + 0 /*QNode.next*/))) * 20u)));
            }
        return pp_call_i(0x800AC9BCu, "iiii", "func_800AC9BC", 4, pp_ai((u32)(n)), pp_ai((u32)(x)), pp_ai((u32)(y)), pp_ai((u32)(out)));
    }
}

PPRet pp_thunk_handbrake_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_handbrake_apply((u32)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_handbrake_apply = { "handbrake_apply", 0x800ACA9Cu, "iiii", 'i', 32, pp_thunk_handbrake_apply, 'g' };

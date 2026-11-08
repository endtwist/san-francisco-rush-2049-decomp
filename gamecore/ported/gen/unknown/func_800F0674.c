/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F0674
 *   ROM addr : 0x800F0674   size: 472 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F0674.c (byte-matched; lock src/blob/func_800F0674.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F0674.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800F0674(u32 op, u32 wp);

/* NOTE: static local func_800F0674.cnt at 0x80156950 (data/linkaddrs.txt, verified in retail code) */

/* NOTE: static local func_800F0674.sp at 0x80156948 (data/linkaddrs.txt, verified in retail code) */

/* NOTE: static local func_800F0674.op1 at 0x80156940 (data/linkaddrs.txt, verified in retail code) */

/* func_800F0674 @ 0x800F0674: mechanically ported by port.py */
s32 pp_func_800F0674(u32 op, u32 wp)
{
    {
        pp_st_u32(0x80156940u, op);
        while (1)
            {
                if ((!pp_ld_u8(wp)))
                    return 0;
                if ((((s32)(pp_ld_u8(wp))) == ((s32)(pp_ld_u8(op)))))
                    break;
                (wp++);
            }
        pp_st_u32(0x80156948u, wp);
        while ((((s32)(pp_ld_u8(wp))) == ((s32)(pp_ld_u8(op)))))
            (wp++);
        while ((((s32)(pp_ld_u8(op))) && ((((s32)(pp_ld_u8((op + (u32)(0) * 1u)))) == ((s32)(pp_ld_u8((op + (u32)(1) * 1u))))))))
            (op++);
        while (1)
            {
                while ((((s32)(pp_ld_u8((++op)))) == 32))
                    ;
                if ((!pp_ld_u8(op)))
                    break;
                for (pp_st_s16(0x80156950u, ((s16)(0))); 1; ((wp++), ({ u32 _t1 = 0x80156950u; s16 _o = pp_ld_s16(_t1); s16 _n = (s16)(_o - 1); pp_st_s16(_t1, _n); _o; })))
                    {
                        while ((!(((((((s32)(pp_ld_u8(wp))) >= 65) && (((s32)(pp_ld_u8(wp))) <= 90))) || (((((s32)(pp_ld_u8(wp))) >= 48) && (((s32)(pp_ld_u8(wp))) <= 57)))))))
                            (wp++);
                        if ((((s32)(pp_ld_u8(wp))) == ((s32)(pp_ld_u8(op)))))
                            break;
                        if ((((!pp_ld_u8(wp))) || (!pp_ld_s16(0x80156950u))))
                            return pp_func_800F0674(pp_ld_u32(0x80156940u), ((u32)(pp_ld_u32(0x80156948u)) + (u32)(1) * 1u));
                    }
                do
                    {
                        (wp++);
                    }
                while ((((((s32)(pp_ld_u8(wp))) == ((s32)(pp_ld_u8(op))))) && ((((s32)(pp_ld_u8((op + (u32)(0) * 1u)))) != ((s32)(pp_ld_u8((op + (u32)(1) * 1u))))))));
            }
        while ((pp_ld_u32(0x80156948u) < wp))
            pp_st_u8(({ u32 _t2 = 0x80156948u; u32 _o = pp_ld_u32(_t2); u32 _n = (u32)(_o + 1); pp_st_u32(_t2, _n); _o; }), ((u8)(33)));
        pp_func_800F0674(pp_ld_u32(0x80156940u), wp);
        return 1;
    }
}

PPRet pp_thunk_func_800F0674(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800F0674((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F0674 = { "func_800F0674", 0x800F0674u, "ii", 'i', 32, pp_thunk_func_800F0674, 'g' };

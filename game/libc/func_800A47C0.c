/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A47C0
 *   ROM addr : 0x800A47C0   size: 252 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A47C0.c (byte-matched; lock src/blob/func_800A47C0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A47C0.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800A47C0(u32 dst, u32 src, u32 n);

/* func_800A47C0 @ 0x800A47C0: mechanically ported by port.py */
u32 pp_func_800A47C0(u32 dst, u32 src, u32 n)
{
    {
        u32 d = (u32)(((u32)(dst)));
        u32 s = (u32)(((u32)(src)));
        if (((s < ((u32)(d))) && (d < ((u32)(((u32)(s) + (u32)(n) * 1u))))))
            {
                (d += (u32)(n) * 1u);
                (s += (u32)(n) * 1u);
                if (((((((u32)(d)) & ((u32)(3)))) == ((u32)(0))) && (((((u32)(s)) & ((u32)(3)))) == ((u32)(0)))))
                    {
                        while ((n >= ((u32)(4))))
                            {
                                pp_st_u32(((u32)(((d -= (u32)(4) * 1u)))), pp_ld_u32(((u32)((((u32)(s) - (u32)(4) * 1u))))));
                                (n = (u32)((u32)n - (u32)(((u32)(4)))));
                                (s -= (u32)(4) * 1u);
                            }
                    }
                while ((n--))
                    {
                        pp_st_u8((--d), pp_ld_u8((--s)));
                    }
            }
        else
            {
                if (((((((u32)(d)) & ((u32)(3)))) == ((u32)(0))) && (((((u32)(s)) & ((u32)(3)))) == ((u32)(0)))))
                    {
                        while ((n >= ((u32)(4))))
                            {
                                pp_st_u32(((u32)(d)), pp_ld_u32(((u32)(s))));
                                (d += (u32)(4) * 1u);
                                (s += (u32)(4) * 1u);
                                (n = (u32)((u32)n - (u32)(((u32)(4)))));
                            }
                    }
                while ((n--))
                    {
                        pp_st_u8((d++), pp_ld_u8((s++)));
                    }
            }
        return dst;
    }
}

PPRet pp_thunk_func_800A47C0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800A47C0((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A47C0 = { "func_800A47C0", 0x800A47C0u, "iii", 'i', 32, pp_thunk_func_800A47C0, 'g' };

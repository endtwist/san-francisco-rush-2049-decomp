/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : memmove
 *   ROM addr : 0x800A47C0   size: 252 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A47C0.c (byte-matched; lock src/blob/func_800A47C0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/libc/memmove.c (see docs/058). */
#include "pp_rt.h"

u32 pp_memmove(u32 dst, u32 src, u32 n);

/* memmove @ 0x800A47C0: mechanically ported by port.py */
u32 pp_memmove(u32 dst, u32 src, u32 n)
{
    {
        u32 d = dst;
        u32 s = src;
        if (s < d && d < s + n * 1u)
            {
                d += n * 1u;
                s += n * 1u;
                if ((d & 3) == 0 && (s & 3) == 0)
                    {
                        while (n >= 4)
                            {
                                pp_st_u32(d -= 4 * 1u, pp_ld_u32(s - 4 * 1u));
                                n = n - 4;
                                s -= 4 * 1u;
                            }
                    }
                while (n--)
                    {
                        pp_st_u8(--d, pp_ld_u8(--s));
                    }
            }
        else
            {
                if ((d & 3) == 0 && (s & 3) == 0)
                    {
                        while (n >= 4)
                            {
                                pp_st_u32(d, pp_ld_u32(s));
                                d += 4 * 1u;
                                s += 4 * 1u;
                                n = n - 4;
                            }
                    }
                while (n--)
                    {
                        pp_st_u8(d++, pp_ld_u8(s++));
                    }
            }
        return dst;
    }
}

PPRet pp_thunk_memmove(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_memmove(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_memmove = { "memmove", 0x800A47C0u, "iii", 'i', 32, pp_thunk_memmove, 'g' };

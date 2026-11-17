/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A464C
 *   ROM addr : 0x800A464C   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A464C.c (byte-matched; lock src/blob/func_800A464C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/libc/func_800A464C.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800A464C(u32 arg0, u32 arg1);

/* func_800A464C @ 0x800A464C: mechanically ported by port.py */
u32 pp_func_800A464C(u32 arg0, u32 arg1)
{
    {
        s32 i;
        u32 p;
        if (pp_ld_u8(arg0) == 0)
            {
                if (pp_ld_u8(arg1) != 0)
                    {
                        return 0;
                    }
                return arg0;
            }
        if (pp_ld_u8(arg0) != 0)
            {
                do
                    {
                        i = 0;
                        p = arg1;
                        while (1)
                            {
                                if (pp_ld_u8(p) == 0)
                                    {
                                        return arg0;
                                    }
                                if (pp_ld_u8(p) != pp_ld_u8(arg0 + (u32)i * 1u))
                                    break;
                                i++;
                                p++;
                            }
                    }
                while (pp_ld_u8(++arg0) != 0);
            }
        return 0;
    }
}

PPRet pp_thunk_func_800A464C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_func_800A464C(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A464C = { "func_800A464C", 0x800A464Cu, "ii", 'i', 32, pp_thunk_func_800A464C, 'g' };

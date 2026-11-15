/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008D0C0
 *   ROM addr : 0x8008D0C0   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008D0C0.c (byte-matched; lock src/blob/func_8008D0C0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008D0C0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008D0C0(u32 arg0);

/* func_8008D0C0 @ 0x8008D0C0: mechanically ported by port.py */
void pp_func_8008D0C0(u32 arg0)
{
    {
        pp_st_s16(arg0, ((s16)(0)));
        if ((((u32)(arg0) + (u32)(44) * 2u) == ((u32)((((u32)((((u32)(0x8015B268u)))) + (u32)(pp_ld_s32(0x801613B4u)) * 88u))))))
            {
                do
                    {
                        ({ u32 _t1 = 0x801613B4u; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o - 1); pp_st_s32(_t1, _n); _n; });
                        (arg0 -= (u32)(44) * 2u);
                        if (pp_ld_s16(arg0))
                            break;
                    }
                while ((pp_ld_s32(0x801613B4u) > 0));
            }
    }
}

PPRet pp_thunk_func_8008D0C0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008D0C0((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008D0C0 = { "func_8008D0C0", 0x8008D0C0u, "i", 'v', 32, pp_thunk_func_8008D0C0, 'g' };

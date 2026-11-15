/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AD5D0
 *   ROM addr : 0x800AD5D0   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_800AD5D0.c (byte-matched; lock src/blob/func_800AD5D0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AD5D0.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800AD5D0(u32 arg0, s32 arg1, u32 arg2);

/* func_800AD5D0 @ 0x800AD5D0: mechanically ported by port.py */
s32 pp_func_800AD5D0(u32 arg0, s32 arg1, u32 arg2)
{
    {
        u32 val;
        s32 cnt;
        s32 t;
        if ((arg1 > 0))
            {
                do
                    {
                        (val = (u32)(((u32)((((((s32)(pp_ld_u8((arg0 + (u32)(0) * 1u)))) << 8)) + ((s32)(pp_ld_u8((arg0 + (u32)(1) * 1u)))))))));
                        (arg0 += (u32)(2) * 1u);
                        if ((((arg1 >= 2)) && ((((t = (s32)(((s32)(pp_ld_u8(arg0)))))), ((t >= 224))))))
                            {
                                (cnt = (s32)((t & (~224))));
                                (arg0 += (u32)(1) * 1u);
                            }
                        else
                            {
                                (cnt = (s32)(0));
                            }
                        (arg1 = (s32)((((arg1 - cnt)) - 1)));
                        do
                            {
                                pp_st_s16(arg2, ((s16)(val)));
                                (cnt = (s32)((s32)cnt - (s32)(1)));
                                (val = (u32)((u32)val + (u32)(((u32)(1)))));
                                (arg2 += (u32)(1) * 2u);
                            }
                        while ((cnt >= 0));
                    }
                while ((arg1 > 0));
            }
        (val = (u32)(((u32)((((((s32)(pp_ld_u8((arg0 + (u32)(0) * 1u)))) << 8)) + ((s32)(pp_ld_u8((arg0 + (u32)(1) * 1u)))))))));
        return ((s32)((val & ((u32)(65535)))));
    }
}

PPRet pp_thunk_func_800AD5D0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800AD5D0((u32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800AD5D0 = { "func_800AD5D0", 0x800AD5D0u, "iii", 'i', 32, pp_thunk_func_800AD5D0, 'g' };

/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008B000
 *   ROM addr : 0x8008B000   size: 216 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/func_8008B000.c (byte-matched; lock src/blob/func_8008B000.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008B000.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8008B000(u16 id, s16 part, u16 value);

/* func_8008B000 @ 0x8008B000: mechanically ported by port.py */
s32 pp_func_8008B000(u16 id, s16 part, u16 value)
{
    {
        u32 m;
        s32 i;
        (m = (u32)((pp_ld_u32(((0x801161F4u + (u32)((((s32)(id)) >> 10)) * 8u) + 0 /*.models*/)) + (u32)((((s32)(id)) & 1023)) * 88u)));
        if ((((s32)(part)) >= 0))
            {
                if ((((s32)(part)) >= ((s32)(pp_ld_s16((m + 22 /*.count*/))))))
                    {
                        return 0;
                    }
                pp_st_u16((((m + 24 /*.part*/) + (u32)(part) * 16u) + 0 /*.value*/), value);
                ({ u32 _t1 = (((m + 24 /*.part*/) + (u32)(part) * 16u) + 2 /*.flags*/); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) | (s32)(32768))); });
            }
        else
            {
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16((m + 22 /*.count*/))))); (i++))
                    {
                        pp_st_u16((((m + 24 /*.part*/) + (u32)(i) * 16u) + 0 /*.value*/), value);
                        ({ u32 _t2 = (((m + 24 /*.part*/) + (u32)(part) * 16u) + 2 /*.flags*/); pp_st_u16(_t2, (u16)((s32)pp_ld_u16(_t2) | (s32)(32768))); });
                    }
            }
        return 1;
    }
}

PPRet pp_thunk_func_8008B000(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8008B000((u16)a[0].v.i, (s16)a[1].v.i, (u16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008B000 = { "func_8008B000", 0x8008B000u, "iii", 'i', 32, pp_thunk_func_8008B000, 'g' };

/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D2128
 *   ROM addr : 0x800D2128   size: 816 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800D2128.c (byte-matched; lock src/blob/func_800D2128.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D2128.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800D2128(f32 value, u32 digits, u8 format);

/* func_800D2128 @ 0x800D2128: mechanically ported by port.py */
s32 pp_func_800D2128(f32 value, u32 digits, u8 format)
{
    {
        u32 integer;
        u32 minutes;
        u32 seconds;
        u32 hundredths;
        if ((value < 0x0.0p+0f))
            (value = (f32)(0x0.0p+0f));
        switch (((s32)(format)))
            {
                case 99:
                    (integer = (u32)(pp_f2i_u32(value)));
                if ((integer >= ((u32)(1000))))
                    (integer = (u32)(((u32)(999))));
                pp_st_u8((digits + (u32)(0) * 1u), ((u8)(pp_rem_u32((pp_div_u32(integer, ((u32)(100)))), ((u32)(10))))));
                pp_st_u8((digits + (u32)(1) * 1u), ((u8)(pp_rem_u32((pp_div_u32(integer, ((u32)(10)))), ((u32)(10))))));
                pp_st_u8((digits + (u32)(2) * 1u), ((u8)(pp_rem_u32(integer, ((u32)(10))))));
                pp_st_u8((digits + (u32)(3) * 1u), ((u8)(0)));
                return 3;
                case 102:
                    (integer = (u32)(pp_f2i_u32(value)));
                (minutes = (u32)(pp_div_u32(integer, ((u32)(60)))));
                (seconds = (u32)(pp_rem_u32(integer, ((u32)(60)))));
                pp_st_u8((digits + (u32)(0) * 1u), ((u8)(pp_rem_u32((pp_div_u32(minutes, ((u32)(10)))), ((u32)(10))))));
                pp_st_u8((digits + (u32)(1) * 1u), ((u8)(pp_rem_u32(minutes, ((u32)(10))))));
                pp_st_u8((digits + (u32)(2) * 1u), ((u8)(pp_div_u32(seconds, ((u32)(10))))));
                pp_st_u8((digits + (u32)(3) * 1u), ((u8)(pp_rem_u32(seconds, ((u32)(10))))));
                (hundredths = (u32)(pp_rem_u32(pp_f2i_u32(((value * 0x1.9000000000000p+6f))), ((u32)(100)))));
                pp_st_u8((digits + (u32)(4) * 1u), ((u8)(pp_div_u32(hundredths, ((u32)(10))))));
                pp_st_u8((digits + (u32)(5) * 1u), ((u8)(pp_rem_u32(hundredths, ((u32)(10))))));
                pp_st_u8((digits + (u32)(6) * 1u), ((u8)(0)));
                return 6;
            }
        return 0;
    }
}

PPRet pp_thunk_func_800D2128(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800D2128((f32)a[0].v.f, (u32)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D2128 = { "func_800D2128", 0x800D2128u, "fii", 'i', 32, pp_thunk_func_800D2128, 'g' };

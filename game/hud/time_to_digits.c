/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : time_to_digits
 *   ROM addr : 0x800D2128   size: 816 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800D2128.c (byte-matched; lock src/blob/func_800D2128.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/hud/time_to_digits.c (see docs/058). */
#include "pp_rt.h"

s32 pp_time_to_digits(f32 value, u32 digits, u8 format);

/* time_to_digits @ 0x800D2128: mechanically ported by port.py */
s32 pp_time_to_digits(f32 value, u32 digits, u8 format)
{
    {
        u32 integer;
        u32 minutes;
        u32 seconds;
        u32 hundredths;
        if (value < 0.0f)
            value = 0.0f;
        switch ((s32)format)
            {
                case 99:
                    integer = pp_f2i_u32(value);
                if (integer >= 1000)
                    integer = 999;
                pp_st_u8(digits + 0 * 1u, (u8)pp_rem_u32(pp_div_u32(integer, 100), 10));
                pp_st_u8(digits + 1 * 1u, (u8)pp_rem_u32(pp_div_u32(integer, 10), 10));
                pp_st_u8(digits + 2 * 1u, (u8)pp_rem_u32(integer, 10));
                pp_st_u8(digits + 3 * 1u, 0);
                return 3;
                case 102:
                    integer = pp_f2i_u32(value);
                minutes = pp_div_u32(integer, 60);
                seconds = pp_rem_u32(integer, 60);
                pp_st_u8(digits + 0 * 1u, (u8)pp_rem_u32(pp_div_u32(minutes, 10), 10));
                pp_st_u8(digits + 1 * 1u, (u8)pp_rem_u32(minutes, 10));
                pp_st_u8(digits + 2 * 1u, (u8)pp_div_u32(seconds, 10));
                pp_st_u8(digits + 3 * 1u, (u8)pp_rem_u32(seconds, 10));
                hundredths = pp_rem_u32(pp_f2i_u32(value * 1.0e2f), 100);
                pp_st_u8(digits + 4 * 1u, (u8)pp_div_u32(hundredths, 10));
                pp_st_u8(digits + 5 * 1u, (u8)pp_rem_u32(hundredths, 10));
                pp_st_u8(digits + 6 * 1u, 0);
                return 6;
            }
        return 0;
    }
}

PPRet pp_thunk_time_to_digits(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_time_to_digits(a[0].v.f, a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_time_to_digits = { "time_to_digits", 0x800D2128u, "fii", 'i', 32, pp_thunk_time_to_digits, 'g' };

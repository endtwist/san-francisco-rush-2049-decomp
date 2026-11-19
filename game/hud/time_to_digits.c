/*
 * time_to_digits — splits a number into decimal digits.
 *
 * Negative values count as 0. Format 99 gives three digits of the integer part (capped at 999), terminated by 0, and returns 3. Format 102 gives
 * minutes (two digits), seconds (two digits) and hundredths (two digits) of a time in seconds, terminated by 0, and returns 6. Any other format returns 0.
 *
 * ROM: 0x800D2128 (816 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

s32 pp_time_to_digits(f32 value, u8 *out, u8 format);

s32 pp_time_to_digits(f32 value, u8 *out, u8 format)
{
    u32 integer;
    u32 minutes;
    u32 seconds;
    u32 hundredths;

    if (value < 0.0f)
        value = 0.0f;
    switch (format) {
    case 99:
        integer = pp_f2i_u32(value);
        if (integer >= 1000)
            integer = 999;
        out[0] = (u8)((integer / 100) % 10);
        out[1] = (u8)((integer / 10) % 10);
        out[2] = (u8)(integer % 10);
        out[3] = 0;
        return 3;
    case 102:
        integer = pp_f2i_u32(value);
        minutes = integer / 60;
        seconds = integer % 60;
        out[0] = (u8)((minutes / 10) % 10);
        out[1] = (u8)(minutes % 10);
        out[2] = (u8)(seconds / 10);
        out[3] = (u8)(seconds % 10);
        hundredths = pp_f2i_u32(value * 1.0e2f) % 100;
        out[4] = (u8)(hundredths / 10);
        out[5] = (u8)(hundredths % 10);
        out[6] = 0;
        return 6;
    }
    return 0;
}

PPRet pp_thunk_time_to_digits(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_time_to_digits(a[0].v.f, (u8 *)nat_ptr(a[1].v.i), (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_time_to_digits = { "time_to_digits", 0x800D2128u, "fii", 'i', 32, pp_thunk_time_to_digits, 'g' };

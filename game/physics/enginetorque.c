/*
 * enginetorque — engine torque from rpm and throttle.
 *
 * Reads a torque curve of s16 rows (12 entries per throttle step) with
 * bilinear interpolation: the rpm splits into steps of 1150 (clamped to
 * 0..10) and the throttle into steps of 14 (clamped to 0..8). The
 * interpolated value is multiplied by the car type's factor (+8 of the
 * tune table) and a table value from 0x801110C4 indexed by two bytes of
 * the model, and returned as an s16.
 *
 * ROM: 0x800E2D18 (488 bytes)
 */
#include "pp_rt.h"
#include "records.h"

static s16 pp_interp(s32 a, s32 b, s32 rem, s32 total);
s16 pp_enginetorque(u32 m, s16 rpm, s16 throttle, u32 torquecurve);

static
s16 pp_interp(s32 a, s32 b, s32 rem, s32 total)
{
    {
        return (s16)(a + pp_div_s32((b - a) * rem, total));
    }
}


s16 pp_enginetorque(u32 m, s16 rpm, s16 throttle, u32 torquecurve)
{
    {
        s16 rindex;
        s16 tindex;
        s16 rrem;
        s16 trem;
        s16 left;
        s16 right;
        u32 low_ptr;
        u32 hi_ptr;
        rindex = (s16)pp_div_s32(rpm, 1150);
        rrem = (s16)pp_rem_s32(rpm, 1150);
        if (rindex < 0)
            {
                rindex = 0;
                rrem = 0;
            }
        if (rindex >= 11)
            {
                rindex = 10;
                rrem = 1150 - 1;
            }
        tindex = (s16)pp_div_s32(throttle, 14);
        trem = (s16)pp_rem_s32(throttle, 14);
        if (tindex >= 9)
            {
                tindex = 8;
                trem = 13;
            }
        low_ptr = torquecurve + (u32)(tindex * 12) * 2u + (u32)(s32)rindex * 2u;
        hi_ptr = torquecurve + (u32)(tindex * 12) * 2u + (u32)(s32)rindex * 2u + 1 * 2u;
        left = pp_interp(pp_ld_s16(low_ptr), pp_ld_s16(hi_ptr), rrem, 1150 - 1);
        low_ptr = torquecurve + (u32)((tindex + 1) * 12) * 2u + (u32)(s32)rindex * 2u;
        hi_ptr = torquecurve + (u32)((tindex + 1) * 12) * 2u + (u32)(s32)rindex * 2u + 1 * 2u;
        right = pp_interp(pp_ld_s16(low_ptr), pp_ld_s16(hi_ptr), rrem, 1150 - 1);
        right = pp_interp(left, right, trem, 14);
        right = (s16)((f32)right * (pp_ld_f32(pp_ld_u32(m + 4 /*.unk4*/) + 8 /*.unk8*/) * pp_ld_f32(0x801110C4u + (u32)LDR(Car, m, category) * 12u + (u32)pp_ld_s8(m + 11 /*.unkB*/) * 4u)));
        return right;
    }
}

PPRet pp_thunk_enginetorque(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_enginetorque(a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_enginetorque = { "enginetorque", 0x800E2D18u, "iiii", 'i', 16, pp_thunk_enginetorque, 'g' };

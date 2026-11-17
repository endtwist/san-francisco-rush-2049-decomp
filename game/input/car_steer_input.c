/*
 * car_steer_input — turns the stick X axis into the car's steering value.
 *
 * st is the car state, in the player's input record. Steering (st+0x720) is 0 while controls are frozen
 * (freeze_ctrl 0x8013FECB). Otherwise the stick X of the player's pad is taken from 0x80140620 and, when the
 * steering binding (map slot 2) is the stick-with-dead-zone kind (25), a dead zone is cut out of it; for any other
 * kind the value is cubed (|x| * |x| * x). The result is rounded to steps of 1/127, only replaces the previous
 * steering when it changed by more than the two thresholds at 0x801244A4 / 0x801244A8, and is negated when the
 * mirror flags (0x80151AD8, 0x80140A04, 0x8013F1D9) call for it.
 *
 * ROM: 0x800E627C (484 bytes)
 */
#include "pp_rt.h"

void pp_car_steer_input(u32 st, u32 in);

void pp_car_steer_input(u32 st, u32 in)
{
    {
        f32 x;
        f32 q;
        f32 d;
        f32 prev;
        if (pp_ld_s8(0x8013FECBu) != 0)
            {
                pp_st_f32(st + 1824 /*.steer*/, 0.0f);
                return;
            }
        x = pp_ld_f32(0x80140620u + pp_ld_u8(in + 1 /*.pad*/) * 8u + 0 * 4u);
        prev = pp_ld_f32(st + 1824 /*.steer*/);
        if (pp_ld_u32(in + 24 /*.map*/ + 2 * 4u) == 25)
            {
                if (x < pp_ld_f32(0x80124498u))
                    {
                        f32 c = pp_ld_f32(0x8012449Cu);
                        x = x + c;
                    }
                else
                    if (pp_ld_f32(0x801244A0u) < x)
                        {
                            x = x - pp_ld_f32(0x801244A0u);
                        }
                    else
                        {
                            x = (f32)0.0;
                        }
            }
        else
            {
                x = ((x >= 0.0f ? x : -x) * (x >= 0.0f ? x : -x)) * x;
            }
        q = x * 127.0f;
        x = (f32)pp_f2i_s32(q < 0.0f ? q - 0.5f : q + 0.5f) / (f32)127;
        d = x - prev;
        if (pp_ld_f32(0x801244A4u) < d)
            {
                prev = x;
            }
        else
            if (d < pp_ld_f32(0x801244A8u))
                {
                    prev = x;
                }
        if ((pp_ld_s8(0x80151AD8u) != 0 || pp_ld_s8(0x80140A04u) != 0) && (pp_ld_s8(0x80151AD8u) == 0 || pp_ld_s8(0x80140A04u) == 0 || pp_ld_s8(0x8013F1D9u) != 0))
            {
                prev = -prev;
            }
        pp_st_f32(st + 1824 /*.steer*/, prev);
    }
}

PPRet pp_thunk_car_steer_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_steer_input(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_steer_input = { "car_steer_input", 0x800E627Cu, "ii", 'v', 32, pp_thunk_car_steer_input, 'g' };

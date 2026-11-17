/*
 * car_pedal_input — turns the player's controls into throttle and brake amounts.
 *
 * st is the car state, in is the player's input record. Both amounts are 0 while controls are frozen (0x8013FECB).
 * Each of throttle (st+0x72C) and brake (st+0x728) comes from its binding (map slot 0 and 1): a stick kind (19 or 25)
 * reads the stick Y axis (brake is the negated Y with a dead zone), kinds 21 and 22 read the analog trigger bytes of the
 * pad record (+12, +13), anything else is a button mask tested against the held buttons (0x8013FED0), giving 0 or 1.
 * Map slot 5 is the reverse button and forces the throttle to 1. The no_brake flag (0x8013F2FC) forces the brake to 0.
 * Both values are rounded to steps of 1/15.
 *
 * ROM: 0x800E6460 (956 bytes)
 */
#include "pp_rt.h"

void pp_car_pedal_input(u32 st, u32 in);

void pp_car_pedal_input(u32 st, u32 in)
{
    {
        f32 q;
        if (pp_ld_s8(0x8013FECBu) != 0)
            {
                pp_st_f32(st + 1836 /*.throttle*/, 0.0f);
                pp_st_f32(st + 1832 /*.brake*/, 0.0f);
                return;
            }
        if (pp_ld_u32(in + 24 /*.map*/ + 0 * 4u) == 19 || pp_ld_u32(in + 24 /*.map*/ + 0 * 4u) == 25)
            {
                pp_st_f32(st + 1836 /*.throttle*/, pp_ld_f32(0x80140620u + pp_ld_u8(in + 1 /*.pad*/) * 8u + 1 * 4u));
                if (pp_ld_f32(st + 1836 /*.throttle*/) < 0.0f)
                    {
                        pp_st_f32(st + 1836 /*.throttle*/, 0.0f);
                    }
            }
        else
            if (pp_ld_u32(in + 24 /*.map*/ + 0 * 4u) == 21)
                {
                    pp_st_f32(st + 1836 /*.throttle*/, (f32)(u32)pp_ld_u8(0x80156CF0u + pp_ld_u8(in + 1 /*.pad*/) * 16u + 12 /*.throttle*/) / 255.0f);
                }
            else
                if (pp_ld_u32(in + 24 /*.map*/ + 0 * 4u) == 22)
                    {
                        pp_st_f32(st + 1836 /*.throttle*/, (f32)(u32)pp_ld_u8(0x80156CF0u + pp_ld_u8(in + 1 /*.pad*/) * 16u + 13 /*.brake*/) / 255.0f);
                    }
                else
                    if (pp_ld_u32(0x8013FED0u + pp_ld_u8(in + 1 /*.pad*/) * 4u) & pp_ld_u32(in + 24 /*.map*/ + 0 * 4u))
                        {
                            pp_st_f32(st + 1836 /*.throttle*/, 1.0f);
                        }
                    else
                        {
                            pp_st_f32(st + 1836 /*.throttle*/, 0.0f);
                        }
        if (pp_ld_u32(0x8013FED0u + pp_ld_u8(in + 1 /*.pad*/) * 4u) & pp_ld_u32(in + 24 /*.map*/ + 5 * 4u))
            {
                pp_st_f32(st + 1836 /*.throttle*/, 1.0f);
            }
        if (pp_ld_s8(0x8013F2FCu) != 0)
            {
                pp_st_f32(st + 1832 /*.brake*/, 0.0f);
            }
        else
            if (pp_ld_u32(in + 24 /*.map*/ + 1 * 4u) == 19 || pp_ld_u32(in + 24 /*.map*/ + 1 * 4u) == 25)
                {
                    pp_st_f32(st + 1832 /*.brake*/, -pp_ld_f32(0x80140620u + pp_ld_u8(in + 1 /*.pad*/) * 8u + 1 * 4u));
                    if (pp_ld_f32(st + 1832 /*.brake*/) < pp_ld_f32(0x801244ACu))
                        {
                            pp_st_f32(st + 1832 /*.brake*/, 0.0f);
                        }
                }
            else
                if (pp_ld_u32(in + 24 /*.map*/ + 1 * 4u) == 21)
                    {
                        pp_st_f32(st + 1832 /*.brake*/, (f32)(u32)pp_ld_u8(0x80156CF0u + pp_ld_u8(in + 1 /*.pad*/) * 16u + 12 /*.throttle*/) / 255.0f);
                    }
                else
                    if (pp_ld_u32(in + 24 /*.map*/ + 1 * 4u) == 22)
                        {
                            pp_st_f32(st + 1832 /*.brake*/, (f32)(u32)pp_ld_u8(0x80156CF0u + pp_ld_u8(in + 1 /*.pad*/) * 16u + 13 /*.brake*/) / 255.0f);
                        }
                    else
                        if (pp_ld_u32(0x8013FED0u + pp_ld_u8(in + 1 /*.pad*/) * 4u) & pp_ld_u32(in + 24 /*.map*/ + 1 * 4u))
                            {
                                pp_st_f32(st + 1832 /*.brake*/, 1.0f);
                            }
                        else
                            {
                                pp_st_f32(st + 1832 /*.brake*/, 0.0f);
                            }
        if (pp_ld_f32(st + 1836 /*.throttle*/) * 15.0f < 0.0f)
            {
                q = pp_ld_f32(st + 1836 /*.throttle*/) * 15.0f - 0.5f;
            }
        else
            {
                q = pp_ld_f32(st + 1836 /*.throttle*/) * 15.0f + 0.5f;
            }
        pp_st_f32(st + 1836 /*.throttle*/, (f32)pp_f2i_s32(q) / (f32)15);
        if (pp_ld_f32(st + 1832 /*.brake*/) * 15.0f < 0.0f)
            {
                q = pp_ld_f32(st + 1832 /*.brake*/) * 15.0f - 0.5f;
            }
        else
            {
                q = pp_ld_f32(st + 1832 /*.brake*/) * 15.0f + 0.5f;
            }
        pp_st_f32(st + 1832 /*.brake*/, (f32)pp_f2i_s32(q) / (f32)15);
    }
}

PPRet pp_thunk_car_pedal_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_pedal_input(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_pedal_input = { "car_pedal_input", 0x800E6460u, "ii", 'v', 32, pp_thunk_car_pedal_input, 'g' };

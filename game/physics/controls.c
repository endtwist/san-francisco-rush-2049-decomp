/*
 * controls — copies the player's inputs into the car model and derives the
 * braking torques.
 *
 * Sets dt from the model time and 1/dt, the steering angle as steer gain *
 * wheel input, the clutch and the throttle (zero while the car is place
 * locked) and the brake. While 0x80152718 or the lock is set the brake is
 * 0.7 with no throttle and the clutch engaged; while 0x8013FECB is set it
 * is 0.33 likewise; a brake above 0.99 becomes 1.0. The commanded gear is
 * the input gear (also the current gear without automatic transmission);
 * a negative flags word forces neutral, clutch in and full brake. For each
 * tyre the brake torque is -brake gain * brake * a roll-off factor that is
 * 0 below |angular velocity| 2, grows by 0.05 per unit and saturates at
 * +/-1 from 10.
 *
 * ROM: 0x800E3430 (756 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_controls(u32 m);


void pp_controls(u32 m)
{
    {
        f32 rolloff;
        s32 i;
        u32 td;
        u32 gc = 0x80152818u + (u32)pp_ld_s16(m + 1990 /*MODELDAT.net_node*/) * 952u;
        pp_st_f32(m + 1588 /*MODELDAT.dt*/, pp_ld_f32(m + 1816 /*MODELDAT.in_modeltime*/));
        pp_st_f32(m + 1592 /*MODELDAT.idt*/, (f32)1 / pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(m + 944 /*MODELDAT.steerangle*/, pp_ld_f32(m + 964 /*MODELDAT.steergain*/) * pp_ld_f32(m + 1824 /*MODELDAT.in_wheel*/));
        pp_st_f32(m + 972 /*MODELDAT.clutch*/, pp_ld_f32(m + 1828 /*MODELDAT.in_clutch*/));
        if (pp_ld_s8(gc + 239 /*CAR_DATA.place_locked*/) == 1)
            {
                pp_st_f32(m + 976 /*MODELDAT.throttle*/, 0.0f);
            }
        else
            {
                pp_st_f32(m + 976 /*MODELDAT.throttle*/, pp_ld_f32(m + 1836 /*MODELDAT.in_throttle*/));
            }
        if (LD(race_over_b) || pp_ld_s8(gc + 239 /*CAR_DATA.place_locked*/))
            {
                pp_st_f32(m + 980 /*MODELDAT.brake*/, 0.7f);
                pp_st_f32(m + 976 /*MODELDAT.throttle*/, 0.0f);
                pp_st_f32(m + 972 /*MODELDAT.clutch*/, 1.0f);
            }
        else
            if (LD(race_over))
                {
                    pp_st_f32(m + 980 /*MODELDAT.brake*/, 0.33f);
                    pp_st_f32(m + 976 /*MODELDAT.throttle*/, 0.0f);
                    pp_st_f32(m + 972 /*MODELDAT.clutch*/, 1.0f);
                }
            else
                {
                    pp_st_f32(m + 980 /*MODELDAT.brake*/, pp_ld_f32(m + 1832 /*MODELDAT.in_brake*/));
                }
        if (pp_ld_f32(m + 980 /*MODELDAT.brake*/) > 0.99f)
            {
                pp_st_f32(m + 980 /*MODELDAT.brake*/, 1.0f);
            }
        if (!pp_ld_s8(m + 10 /*MODELDAT.autotrans*/))
            {
                pp_st_s16(m + 1014 /*MODELDAT.commandgear*/, pp_st_s16(m + 1012 /*MODELDAT.gear*/, pp_ld_s8(m + 1840 /*MODELDAT.in_gear*/)));
            }
        else
            {
                pp_st_s16(m + 1014 /*MODELDAT.commandgear*/, pp_ld_s8(m + 1840 /*MODELDAT.in_gear*/));
            }
        if (pp_ld_s32(m + 1808 /*MODELDAT.flags*/) < 0)
            {
                pp_st_s16(m + 1014 /*MODELDAT.commandgear*/, 0);
                pp_st_s16(m + 1012 /*MODELDAT.gear*/, 0);
                pp_st_f32(m + 972 /*MODELDAT.clutch*/, 1.0f);
                pp_st_f32(m + 980 /*MODELDAT.brake*/, 1.0f);
            }
        for (i = 0, td = m + 1072 /*MODELDAT.tires*/ + 0 * 92u; i < 4; ++i, ({ u32 _o = td; td += 92u; td; }))
            {
                if (pp_ld_f32(td + 72 /*tiredes.angvel*/) > 0.0f)
                    {
                        if (pp_ld_f32(td + 72 /*tiredes.angvel*/) < 1.0e1f)
                            {
                                if (pp_ld_f32(td + 72 /*tiredes.angvel*/) < 2.0f)
                                    {
                                        rolloff = 0.0f;
                                    }
                                else
                                    {
                                        rolloff = pp_ld_f32(td + 72 /*tiredes.angvel*/) * 0.05f;
                                    }
                            }
                        else
                            {
                                rolloff = 1.0f;
                            }
                    }
                else
                    {
                        if (pp_ld_f32(td + 72 /*tiredes.angvel*/) > -1.0e1f)
                            {
                                if (pp_ld_f32(td + 72 /*tiredes.angvel*/) > -2.0f)
                                    {
                                        rolloff = 0.0f;
                                    }
                                else
                                    {
                                        rolloff = pp_ld_f32(td + 72 /*tiredes.angvel*/) * 0.05f;
                                    }
                            }
                        else
                            {
                                rolloff = -1.0f;
                            }
                    }
                pp_st_f32(m + 948 /*MODELDAT.torque*/ + (u32)i * 4u, (-pp_ld_f32(m + 988 /*MODELDAT.brakegain*/ + (u32)i * 4u) * pp_ld_f32(m + 980 /*MODELDAT.brake*/)) * rolloff);
            }
    }
}

PPRet pp_thunk_controls(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controls(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_controls = { "controls", 0x800E3430u, "i", 'v', 32, pp_thunk_controls, 'g' };

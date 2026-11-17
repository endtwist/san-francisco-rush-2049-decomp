/*
 * drivetrain — per-car drivetrain step: engine, transmission and torque
 * split.
 *
 * Runs the automatic shift (when the model's autotrans byte is set), the
 * engine, the transmission and the clutch slip, setting the driveshaft
 * angular velocity from the two rear tyres. The drive torque is then added
 * to the rear tyres' torques: evenly when the limited-slip flag is off or
 * the rear load is below 500, all to one tyre when the other has no load,
 * else in proportion to the loads. The rear tyres' inverse inertia is set
 * to twice the effective driveshaft value.
 *
 * ROM: 0x800E32CC (356 bytes)
 */
#include "pp_rt.h"

void pp_drivetrain(u32 m);


void pp_drivetrain(u32 m)
{
    {
        f32 rearload;
        if (pp_ld_s8(m + 10 /*Model2056.autotrans*/))
            pp_call_v(0x800E31D4u, "i", "autoshift", 1, pp_ai(m));
        pp_call_v(0x800E2F00u, "i", "engine", 1, pp_ai(m));
        pp_call_v(0x800E2C70u, "i", "transmission", 1, pp_ai(m));
        pp_st_f32(m + 1052 /*Model2056.dwangvel*/, (pp_ld_f32(m + 1072 /*Model2056.tires*/ + 2 * 92u + 72 /*Tire92.angvel*/) + pp_ld_f32(m + 1072 /*Model2056.tires*/ + 3 * 92u + 72 /*Tire92.angvel*/)) * (f32)0.5);
        pp_call_v(0x800E2AC4u, "i", "whatslips", 1, pp_ai(m));
        rearload = pp_ld_f32(m + 100 /*Model2056.tireforce*/ + 2 * 12u + 1 * 4u) + pp_ld_f32(m + 100 /*Model2056.tireforce*/ + 3 * 12u + 1 * 4u);
        if (!pp_ld_s8(m + 1448 /*Model2056.magicdif*/) || rearload < (f32)500)
            {
                pp_st_f32(m + 948 /*Model2056.torque*/ + 2 * 4u, pp_ld_f32(m + 948 /*Model2056.torque*/ + 2 * 4u) + pp_ld_f32(m + 1040 /*Model2056.dwtorque*/) * (f32)0.5);
                pp_st_f32(m + 948 /*Model2056.torque*/ + 3 * 4u, pp_ld_f32(m + 948 /*Model2056.torque*/ + 3 * 4u) + pp_ld_f32(m + 1040 /*Model2056.dwtorque*/) * (f32)0.5);
            }
        else
            if (pp_ld_f32(m + 100 /*Model2056.tireforce*/ + 2 * 12u + 1 * 4u) <= (f32)0)
                {
                    pp_st_f32(m + 948 /*Model2056.torque*/ + 2 * 4u, (f32)0);
                    pp_st_f32(m + 948 /*Model2056.torque*/ + 3 * 4u, pp_ld_f32(m + 948 /*Model2056.torque*/ + 3 * 4u) + pp_ld_f32(m + 1040 /*Model2056.dwtorque*/));
                }
            else
                if (pp_ld_f32(m + 100 /*Model2056.tireforce*/ + 3 * 12u + 1 * 4u) <= (f32)0)
                    {
                        pp_st_f32(m + 948 /*Model2056.torque*/ + 3 * 4u, (f32)0);
                        pp_st_f32(m + 948 /*Model2056.torque*/ + 2 * 4u, pp_ld_f32(m + 948 /*Model2056.torque*/ + 2 * 4u) + pp_ld_f32(m + 1040 /*Model2056.dwtorque*/));
                    }
                else
                    {
                        pp_st_f32(m + 948 /*Model2056.torque*/ + 2 * 4u, pp_ld_f32(m + 948 /*Model2056.torque*/ + 2 * 4u) + (pp_ld_f32(m + 1040 /*Model2056.dwtorque*/) * pp_ld_f32(m + 100 /*Model2056.tireforce*/ + 2 * 12u + 1 * 4u)) / rearload);
                        pp_st_f32(m + 948 /*Model2056.torque*/ + 3 * 4u, pp_ld_f32(m + 948 /*Model2056.torque*/ + 3 * 4u) + (pp_ld_f32(m + 1040 /*Model2056.dwtorque*/) * pp_ld_f32(m + 100 /*Model2056.tireforce*/ + 3 * 12u + 1 * 4u)) / rearload);
                    }
        pp_st_f32(m + 1072 /*Model2056.tires*/ + 2 * 92u + 20 /*Tire92.invmi*/, pp_ld_f32(m + 1048 /*Model2056.efdwinvmi*/) * (f32)2);
        pp_st_f32(m + 1072 /*Model2056.tires*/ + 3 * 92u + 20 /*Tire92.invmi*/, pp_ld_f32(m + 1048 /*Model2056.efdwinvmi*/) * (f32)2);
    }
}

PPRet pp_thunk_drivetrain(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_drivetrain(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_drivetrain = { "drivetrain", 0x800E32CCu, "i", 'v', 32, pp_thunk_drivetrain, 'g' };

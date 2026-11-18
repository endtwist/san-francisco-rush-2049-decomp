/*
 * whatslips — clutch and engine speed step.
 *
 * Works out the clutch torque limit from the clutch pedal (zero above 0.8,
 * else (0.8 - clutch) * 1.25 * params clutchmaxt, scaled by the tuning clutch
 * gain) and decides whether the engine is slipping against the driveline
 * (engine speed above clutch speed = driveshaft speed * total ratio). With
 * the clutch fully out or in neutral it frees the engine: no clutch torque,
 * engine speed integrated from engine torque alone. Otherwise it applies the
 * clutch torque (positive while slipping, negative when not), and locks the
 * engine speed to the clutch speed when one step would cross it. It also
 * stores the effective driveline inverse inertia and the torque passed to the
 * driveline. Engine speed is never allowed below 1000 rpm.
 *
 * ROM: 0x800E2AC4 (428 bytes)
 */
#include "pp_rt.h"
#include "records.h"

void pp_whatslips(u32 m);

/* whatslips @ 0x800E2AC4 */
void pp_whatslips(u32 m)
{
    {
        f32 totratsq;
        f32 curclmaxt;
        f32 angvel;
        s32 was_slipping;
        totratsq = LDR(Car, m, total_ratio) * LDR(Car, m, total_ratio);
        if (LDR(Car, m, engine_rpm) < (f32)((f64)1000 * ((2.0 * 3.14159) / 6.0e1)))
            STR(Car, m, engine_rpm, (f32)((f64)1000 * ((2.0 * 3.14159) / 6.0e1)));
        if ((f32)0.8 < LDR(Car, m, clutch))
            curclmaxt = (f32)0;
        else
            curclmaxt = (((f32)0.8 - LDR(Car, m, clutch)) * (f32)1.25) * pp_ld_f32(pp_ld_u32(m + 0 /*Model2056.parameters*/) + 168 /*Parameters.clutchmaxt*/);
        if (LDR(Car, m, gear_3f4) == 0 || curclmaxt == (f32)0)
            {
                STR(Car, m, clutch_torque, (f32)0);
                STR(Car, m, dw_torque, (f32)0);
                STR(Car, m, clutch_ang_vel, LDR(Car, m, engine_rpm));
                STR(Car, m, engine_rpm, LDR(Car, m, engine_rpm) + (LDR(Car, m, engine_torque) * pp_ld_f32(pp_ld_u32(m + 0 /*Model2056.parameters*/) + 160 /*Parameters.enginvmi*/)) * pp_ld_f32(m + 1588 /*Model2056.dt*/));
                STR(Car, m, efdw_inv_inertia, LDR(Car, m, dw_inv_inertia));
                return;
            }
        curclmaxt = curclmaxt * pp_ld_f32(pp_ld_u32(m + 4 /*Model2056.tuning*/) + 16 /*Tuning.clutch_gain*/);
        STR(Car, m, clutch_ang_vel, LDR(Car, m, dw_ang_vel) * LDR(Car, m, total_ratio));
        was_slipping = 0;
        if (LDR(Car, m, engine_rpm) > LDR(Car, m, clutch_ang_vel))
            was_slipping = 1;
        if (was_slipping)
            STR(Car, m, clutch_torque, curclmaxt);
        else
            STR(Car, m, clutch_torque, -curclmaxt);
        angvel = ((LDR(Car, m, engine_torque) - LDR(Car, m, clutch_torque)) * pp_ld_f32(pp_ld_u32(m + 0 /*Model2056.parameters*/) + 160 /*Parameters.enginvmi*/)) * pp_ld_f32(m + 1588 /*Model2056.dt*/);
        if ((LDR(Car, m, engine_rpm) + angvel > LDR(Car, m, clutch_ang_vel)) ^ was_slipping)
            {
                STR(Car, m, engine_rpm, LDR(Car, m, clutch_ang_vel));
                STR(Car, m, clutch_torque, LDR(Car, m, engine_torque));
            }
        else
            STR(Car, m, engine_rpm, LDR(Car, m, engine_rpm) + angvel);
        STR(Car, m, efdw_inv_inertia, (f32)1.0 / ((f32)1.0 / LDR(Car, m, dw_inv_inertia) + totratsq / pp_ld_f32(pp_ld_u32(m + 0 /*Model2056.parameters*/) + 160 /*Parameters.enginvmi*/)));
        STR(Car, m, dw_torque, LDR(Car, m, clutch_torque) * LDR(Car, m, total_ratio));
    }
}

PPRet pp_thunk_whatslips(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_whatslips(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_whatslips = { "whatslips", 0x800E2AC4u, "i", 'v', 32, pp_thunk_whatslips, 'g' };

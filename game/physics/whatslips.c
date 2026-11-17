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

void pp_whatslips(u32 m);

/* whatslips @ 0x800E2AC4 */
void pp_whatslips(u32 m)
{
    {
        f32 totratsq;
        f32 curclmaxt;
        f32 angvel;
        s32 was_slipping;
        totratsq = pp_ld_f32(m + 1068 /*Model2056.totalratio*/) * pp_ld_f32(m + 1068 /*Model2056.totalratio*/);
        if (pp_ld_f32(m + 1032 /*Model2056.engangvel*/) < (f32)((f64)1000 * ((2.0 * 3.14159) / 6.0e1)))
            pp_st_f32(m + 1032 /*Model2056.engangvel*/, (f32)((f64)1000 * ((2.0 * 3.14159) / 6.0e1)));
        if ((f32)0.8 < pp_ld_f32(m + 972 /*Model2056.clutch*/))
            curclmaxt = (f32)0;
        else
            curclmaxt = (((f32)0.8 - pp_ld_f32(m + 972 /*Model2056.clutch*/)) * (f32)1.25) * pp_ld_f32(pp_ld_u32(m + 0 /*Model2056.parameters*/) + 168 /*Parameters.clutchmaxt*/);
        if (pp_ld_s16(m + 1012 /*Model2056.gear*/) == 0 || curclmaxt == (f32)0)
            {
                pp_st_f32(m + 1056 /*Model2056.clutchtorque*/, (f32)0);
                pp_st_f32(m + 1040 /*Model2056.dwtorque*/, (f32)0);
                pp_st_f32(m + 1060 /*Model2056.clutchangvel*/, pp_ld_f32(m + 1032 /*Model2056.engangvel*/));
                pp_st_f32(m + 1032 /*Model2056.engangvel*/, pp_ld_f32(m + 1032 /*Model2056.engangvel*/) + (pp_ld_f32(m + 1028 /*Model2056.engtorque*/) * pp_ld_f32(pp_ld_u32(m + 0 /*Model2056.parameters*/) + 160 /*Parameters.enginvmi*/)) * pp_ld_f32(m + 1588 /*Model2056.dt*/));
                pp_st_f32(m + 1048 /*Model2056.efdwinvmi*/, pp_ld_f32(m + 1044 /*Model2056.dwinvmi*/));
                return;
            }
        curclmaxt = curclmaxt * pp_ld_f32(pp_ld_u32(m + 4 /*Model2056.tuning*/) + 16 /*Tuning.clutch_gain*/);
        pp_st_f32(m + 1060 /*Model2056.clutchangvel*/, pp_ld_f32(m + 1052 /*Model2056.dwangvel*/) * pp_ld_f32(m + 1068 /*Model2056.totalratio*/));
        was_slipping = 0;
        if (pp_ld_f32(m + 1032 /*Model2056.engangvel*/) > pp_ld_f32(m + 1060 /*Model2056.clutchangvel*/))
            was_slipping = 1;
        if (was_slipping)
            pp_st_f32(m + 1056 /*Model2056.clutchtorque*/, curclmaxt);
        else
            pp_st_f32(m + 1056 /*Model2056.clutchtorque*/, -curclmaxt);
        angvel = ((pp_ld_f32(m + 1028 /*Model2056.engtorque*/) - pp_ld_f32(m + 1056 /*Model2056.clutchtorque*/)) * pp_ld_f32(pp_ld_u32(m + 0 /*Model2056.parameters*/) + 160 /*Parameters.enginvmi*/)) * pp_ld_f32(m + 1588 /*Model2056.dt*/);
        if ((pp_ld_f32(m + 1032 /*Model2056.engangvel*/) + angvel > pp_ld_f32(m + 1060 /*Model2056.clutchangvel*/)) ^ was_slipping)
            {
                pp_st_f32(m + 1032 /*Model2056.engangvel*/, pp_ld_f32(m + 1060 /*Model2056.clutchangvel*/));
                pp_st_f32(m + 1056 /*Model2056.clutchtorque*/, pp_ld_f32(m + 1028 /*Model2056.engtorque*/));
            }
        else
            pp_st_f32(m + 1032 /*Model2056.engangvel*/, pp_ld_f32(m + 1032 /*Model2056.engangvel*/) + angvel);
        pp_st_f32(m + 1048 /*Model2056.efdwinvmi*/, (f32)1.0 / ((f32)1.0 / pp_ld_f32(m + 1044 /*Model2056.dwinvmi*/) + totratsq / pp_ld_f32(pp_ld_u32(m + 0 /*Model2056.parameters*/) + 160 /*Parameters.enginvmi*/)));
        pp_st_f32(m + 1040 /*Model2056.dwtorque*/, pp_ld_f32(m + 1056 /*Model2056.clutchtorque*/) * pp_ld_f32(m + 1068 /*Model2056.totalratio*/));
    }
}

PPRet pp_thunk_whatslips(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_whatslips(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_whatslips = { "whatslips", 0x800E2AC4u, "i", 'v', 32, pp_thunk_whatslips, 'g' };

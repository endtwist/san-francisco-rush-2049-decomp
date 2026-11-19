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
 * Native: the car is a Car (engangvel +0x408 engine speed, engtorque, clutch, clutchtorque, clutchangvel, dwangvel, dwtorque, dwinvmi,
 * efdwinvmi, totalratio, gear_3F4, dt_634_), its parameter record Car.tires (CarSpec enginvmi, clutchmaxt) and tuning record Car.params
 * (CarTuning clutch_gain).
 *
 * ROM: 0x800E2AC4 (428 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void whatslips(Car *m);

/* whatslips @ 0x800E2AC4 */
void whatslips(Car *m)
{
    const CarSpec *spec = m->tires;
    f32 totratsq;
    f32 curclmaxt;
    f32 angvel;
    s32 was_slipping;

    totratsq = m->totalratio * m->totalratio;
    if (m->engangvel < (f32)((f64)1000 * ((2.0 * 3.14159) / 6.0e1)))
        m->engangvel = (f32)((f64)1000 * ((2.0 * 3.14159) / 6.0e1));
    if ((f32)0.8 < m->clutch)
        curclmaxt = (f32)0;
    else
        curclmaxt = (((f32)0.8 - m->clutch) * (f32)1.25) * spec->clutchmaxt;
    if (m->gear_3F4 == 0 || curclmaxt == (f32)0) {
        m->clutchtorque = (f32)0;
        m->dwtorque = (f32)0;
        m->clutchangvel = m->engangvel;
        m->engangvel = m->engangvel + (m->engtorque * spec->enginvmi) * m->dt_634_;
        m->efdwinvmi = m->dwinvmi;
        return;
    }
    curclmaxt = curclmaxt * m->params->clutch_gain;
    m->clutchangvel = m->dwangvel * m->totalratio;
    was_slipping = 0;
    if (m->engangvel > m->clutchangvel)
        was_slipping = 1;
    if (was_slipping)
        m->clutchtorque = curclmaxt;
    else
        m->clutchtorque = -curclmaxt;
    angvel = ((m->engtorque - m->clutchtorque) * spec->enginvmi) * m->dt_634_;
    if ((m->engangvel + angvel > m->clutchangvel) ^ was_slipping) {
        m->engangvel = m->clutchangvel;
        m->clutchtorque = m->engtorque;
    } else {
        m->engangvel = m->engangvel + angvel;
    }
    m->efdwinvmi = (f32)1.0 / ((f32)1.0 / m->dwinvmi + totratsq / spec->enginvmi);
    m->dwtorque = m->clutchtorque * m->totalratio;
}

PPRet pp_thunk_whatslips(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    whatslips((Car *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_whatslips = { "whatslips", 0x800E2AC4u, "i", 'v', 32, pp_thunk_whatslips, 'g' };

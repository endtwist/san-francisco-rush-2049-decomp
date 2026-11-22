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
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef drivetrain   /* rom_calls.h: the registry call macro of this function */
#undef autoshift
#undef engine
#undef transmission
#undef whatslips

void drivetrain(Car *car);
void autoshift(Car *car);
void engine(Car *car);
void transmission(Car *car);
void whatslips(Car *car);

void drivetrain(Car *car)
{
    f32 rearload;

    if (car->autotrans != 0)
        autoshift(car);
    engine(car);
    transmission(car);
    car->dwangvel = (car->tire2_angvel + car->tire3_angvel) * 0.5f;
    whatslips(car);
    rearload = car->TIREFORCE_2_y_80 + car->TIREFORCE_3_y;
    if (car->magicdif == 0 || rearload < 500.0f) {
        car->torque_2 = car->torque_2 + car->dwtorque * 0.5f;
        car->torque_3 = car->torque_3 + car->dwtorque * 0.5f;
    } else if (car->TIREFORCE_2_y_80 <= 0.0f) {
        car->torque_2 = 0.0f;
        car->torque_3 = car->torque_3 + car->dwtorque;
    } else if (car->TIREFORCE_3_y <= 0.0f) {
        car->torque_3 = 0.0f;
        car->torque_2 = car->torque_2 + car->dwtorque;
    } else {
        car->torque_2 = car->torque_2 + (car->dwtorque * car->TIREFORCE_2_y_80) / rearload;
        car->torque_3 = car->torque_3 + (car->dwtorque * car->TIREFORCE_3_y) / rearload;
    }
    car->tire2_invmi = car->efdwinvmi * 2.0f;
    car->tire3_invmi = car->efdwinvmi * 2.0f;
}

PPRet pp_thunk_drivetrain(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    drivetrain((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_drivetrain = { "drivetrain", 0x800E32CCu, "i", 'v', 32, pp_thunk_drivetrain, 'g' };

/*
 * phys_phase_e — pipeline phase E: sums the torque on the car.
 *
 * Clears the torque (Car.M) and adds force x arm for each wheel: the four tire
 * forces with the arm's y raised by the suspension compression, then the
 * four body forces with arm y = 0. The arms are the tire positions of the car's
 * parameter block. When Car.flags & 0x10 is clear, all four wheel heights exceed 5 and
 * game_mode is not 6, state_3F8 is set from flagB; if set and the car's player record
 * has an input record, a pitch and roll term (its sy and sx times unk_5b8 and speed,
 * with the sign flipped by mirror_b) is added. Otherwise state_3F8 is cleared. The centre
 * moment is added last.
 *
 * ROM: 0x800E15A0 (1280 bytes)
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "physics/physai.h"

void phys_phase_e(Car *car);

#define RUN(first, last, n) (offsetof(Car, last) == offsetof(Car, first) + sizeof(f32) * ((n) - 1))
_Static_assert(RUN(M_x, M_z, 3), "M is not three consecutive floats");
_Static_assert(RUN(TIREFORCE_0_x, TIREFORCE_3_z_90, 12), "the tire forces are not twelve consecutive floats");
_Static_assert(RUN(BODYFORCE_0_x, BODYFORCE_3_z_F0, 12), "the body forces are not twelve consecutive floats");
_Static_assert(RUN(suscomp_0, suscomp_3, 4), "suscomp is not four consecutive floats");
_Static_assert(RUN(CENTERMOMENT_x, CENTERMOMENT_z, 3), "the centre moment is not three consecutive floats");

/* adds f x r to the torque */
static void add_cross(Car *car, const f32 *f, const f32 r[3])
{
    f32 c0 = f[1] * r[2] - f[2] * r[1];
    f32 c1 = f[2] * r[0] - f[0] * r[2];
    f32 c2 = f[0] * r[1] - f[1] * r[0];

    car->M_x = car->M_x + c0;
    car->M_y_20 = car->M_y_20 + c1;
    car->M_z = car->M_z + c2;
}

/* phys_phase_e @ 0x800E15A0 */
void phys_phase_e(Car *car)
{
    const CarSpec *spec = car->tires;
    const f32 *const suscomp = &car->suscomp_0;
    const f32 *const tire_force = &car->TIREFORCE_0_x;
    const f32 *const body_force = &car->BODYFORCE_0_x;
    const f32 *const moment = &car->CENTERMOMENT_x;
    const f32 *const gap = car->wheel_gap;
    f32 r[3];
    s32 i;
    s32 k;

    car->M_x = 0.0f;
    car->M_y_20 = 0.0f;
    car->M_z = 0.0f;
    for (i = 0; i < 4; i++) {
        r[0] = spec->tire_pos_x[i];
        r[1] = spec->tire_pos_y[i];
        r[2] = spec->tire_positions[i];
        r[1] = r[1] + suscomp[i];
        add_cross(car, tire_force + 3 * i, r);
    }
    for (i = 0; i < 4; i++) {
        r[0] = spec->tire_pos_x[i];
        r[1] = spec->tire_pos_y[i];
        r[2] = spec->tire_positions[i];
        r[1] = 0.0f;
        add_cross(car, body_force + 3 * i, r);
    }
    if (!(car->flags & 0x10) && gap[0] > 5.0f && gap[1] > 5.0f && gap[2] > 5.0f && gap[3] > 5.0f && game_mode != 6) {
        car->state_3F8 = car->flagB ? 1 : 0;
        if (car->state_3F8) {
            const CarData *rec = &game_car[NAT_IDX(car->slot_7C6, 6)];
            const PlayerRec *input = rec->pl_input;

            if (input != NULL) {
                f32 g = car->unk_5b8;
                f32 k2 = car->magvel_3F0;
                s32 sign;

                car->M_x = car->M_x - input->sy * g * k2;
                sign = mirror_b.unk_0_0 ? -1 : 1;
                car->M_z = car->M_z + input->sx * g * k2 * (f32)sign;
            }
        }
    } else {
        car->state_3F8 = 0;
    }
    for (k = 0; k < 3; k++)
        (&car->M_x)[k] = (&car->M_x)[k] + moment[k];
}

PPRet pp_thunk_phys_phase_e(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    phys_phase_e((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_phys_phase_e = { "torques", 0x800E15A0u, "i", 'v', 32, pp_thunk_phys_phase_e, 'h' };

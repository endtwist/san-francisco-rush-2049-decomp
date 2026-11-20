/*
 * check_if_finished_resurrecting — completes a car's respawn once its flight
 * has ended.
 *
 * Does nothing unless the car's respawn state (moving_state, +1732) is -2,
 * the value update_resurrecting_car leaves when the flight is over. Then it sets
 * it to -1, clears `selected` (+1820), copies the respawn position
 * (+1632) into the init position (+1748) and the 3x3 orientation at +1656
 * into +1760, and runs syminit on the car to reset its physics state. The
 * speed (+1724) selects the start setting: 2 when it is at least 44, else 1,
 * stored in +1840, +1012 and +1014. The velocity z of the four tires (+156 + 12 i) is
 * then set to the speed, the first one also at +72, and each tire's angular velocity
 * (+1144 + 92 i) is that divided by the tire radius (+1072 + 92 i). Last, `selected`
 * of the car in the slot named by the car (+1990) is set to 1.
 *
 * ROM: 0x800D1248 (324 bytes)
 * Native: takes the car (cars[]). mat3_copy and syminit are converted: the end state calls them directly, the harness replays the
 * registry calls.
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/car_tire.h"
#include "rom_calls.h"

void pp_check_if_finished_resurrecting(Car *car);
void (mat3_copy)(const f32 *src, f32 *dst);
void pp_syminit(Car *car);

_Static_assert(offsetof(Car, TIREV_3_z) == offsetof(Car, TIREV_0_z) + 9 * sizeof(f32), "the tire velocities are not twelve consecutive floats");

void pp_check_if_finished_resurrecting(Car *car)
{
    s32 i;

    if (car->respawn != -2)
        return;
    car->selected = 0;
    car->respawn = -1;
    car->init_pos[0] = car->raw_660;
    car->init_pos[1] = car->unk_664;
    car->init_pos[2] = car->raw_668;
    NAT_CALL(mat3_copy(nat_map_n64(&car->resurrect_uvs_00), nat_map_n64(&car->inituv_0)), (mat3_copy)(&car->resurrect_uvs_00, &car->inituv_0));
    NAT_CALL(syminit(nat_map_n64(car)), pp_syminit(car));
    if ((f32)car->speed >= 44.0f) {
        car->gear_730 = 2;
        car->commandgear = 2;
        car->gear_3F4 = 2;
    } else {
        car->gear_730 = 1;
        car->commandgear = 1;
        car->gear_3F4 = 1;
    }
    car->V_z_48 = (f32)car->speed;
    for (i = 0; i < 4; i++) {
        CarTireRef tire = car_tire_ref(car, i);
        f32 *vz = &car->TIREV_0_z + 3 * i;

        *vz = (f32)car->speed;
        *tire.angvel = *vz / *tire.tradius;
    }
    NAT_AT(cars, car->slot_7C6).selected = 1;
}

PPRet pp_thunk_check_if_finished_resurrecting(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_check_if_finished_resurrecting((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_check_if_finished_resurrecting = { "check_if_finished_resurrecting", 0x800D1248u, "i", 'v', 32, pp_thunk_check_if_finished_resurrecting, 'g' };

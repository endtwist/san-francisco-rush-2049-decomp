/*
 * syminit — initialises the physics state of a car.
 *
 * Calls initialize on the body, sets the input fields to neutral (steer, clutch
 * and brake 0, throttle (gas) 1.0, gear 1), then runs road and positions and
 * sets the rpm from the engine angular velocity scaled by two constants.
 *
 * ROM: 0x800D11BC (140 bytes)
 * Native: takes the car (cars[]). road is converted (pa_phase_a.c): the end state calls it directly, the harness replays the registry call;
 * initialize and positions are registry calls with the car's N64 address until they are converted.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "rom_calls.h"

void pp_syminit(Car *car);
void (road)(Car *car);

/* syminit @ 0x800D11BC */
void pp_syminit(Car *car)
{
    initialize(nat_map_n64(car));
    car->steer = 0.0f;
    car->mainin_clutch = 0.0f;
    car->brake_728 = 0.0f;
    car->gas = 1.0f;
    car->gear_730 = 1;
    NAT_CALL(road(nat_map_n64(car)), (road)(car));
    positions(nat_map_n64(car));
    car->rpm = (s16)pp_f2i_s32((car->engangvel * unk_8012416C) * unk_80124170);
}

PPRet pp_thunk_syminit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_syminit((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_syminit = { "syminit", 0x800D11BCu, "i", 'v', 32, pp_thunk_syminit, 'g' };

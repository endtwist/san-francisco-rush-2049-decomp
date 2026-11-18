/*
 * downshift -- drops one gear when the shift timer allows.
 *
 * If the gear is 2 or higher and the shift time is before the model clock, the gear goes down by one and
 * the shift time is set to the clock plus 1.0.
 *
 * ROM: 0x800E30AC (72 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void downshift(Car *car);

void downshift(Car *car)
{
    if (car->gear_3F4 >= 2) {
        f32 clock = car->clock;
        if (car->shifttime < clock) {
            car->gear_3F4 = (s16)(car->gear_3F4 - 1);
            car->shifttime = clock + 1.0f;
        }
    }
}

PPRet pp_thunk_downshift(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    downshift((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_downshift = { "downshift", 0x800E30ACu, "i", 'v', 32, pp_thunk_downshift, 'g' };

/*
 * upshift -- moves a car up one gear when the shift timer allows it.
 *
 * If the gear is below 4 and the shift-lockout time is earlier than the model clock, the gear goes up by
 * one and the lockout is set to the clock plus 1.0.
 *
 * ROM: 0x800E30F4 (72 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void upshift(Car *car);

void upshift(Car *car)
{
    if (car->gear_3F4 < 4) {
        f32 clock = car->clock;
        if (car->shifttime < clock) {
            car->gear_3F4 = (s16)(car->gear_3F4 + 1);
            car->shifttime = clock + 1.0f;
        }
    }
}

PPRet pp_thunk_upshift(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    upshift((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_upshift = { "upshift", 0x800E30F4u, "i", 'v', 32, pp_thunk_upshift, 'g' };

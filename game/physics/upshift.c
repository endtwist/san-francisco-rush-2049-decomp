/*
 * upshift -- moves a car up one gear when the shift timer allows it.
 *
 * If the gear is below 4 and the shift-lockout time is earlier than the model clock, the gear goes up by
 * one and the lockout is set to the clock plus 1.0.
 *
 * ROM: 0x800E30F4 (72 bytes)
 */
#include "native/types.h"

void upshift(Car *car);

void upshift(Car *car)
{
    if (car->gear < 4) {
        f32 clock = car->clock;
        if (car->shifttime < clock) {
            car->gear = (s16)(car->gear + 1);
            car->shifttime = clock + 1.0f;
        }
    }
}

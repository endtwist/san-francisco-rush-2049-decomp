/* gamecore/physics/pa_pre_sub.c — 0x800E31D4 (248 bytes): automatic gear
 * selection, called from the pre-phase 0x800E32CC when car+0xA is set
 * (docs/067). Was "car_pre_sub" (a GC_STUB with a ROM seam) in gamecore.
 *
 *   fact   = (throttle car+0x3D0 + 3.0) * 0.25          (immediates)
 *   up     = tune(car+4)+0x14 * params(car+0)+0xAC * fact   (shift gain x upshift rpm)
 *   down   = tune(car+4)+0x14 * params(car+0)+0xB0 * fact   (x downshift rpm)
 *   commanded gear s16 car+0x3F6 == 0 (neutral) or -1 (reverse): gear
 *     car+0x3F4 = commanded, done;
 *   else: gear 0 / -1 -> 0x800E313C(car, up, down) (pick the forward gear);
 *         engine speed car+0x408 > up   -> 0x800E30F4(car) (upshift);
 *         car+0x408 (re-read) < down    -> 0x800E30AC(car) (downshift). */
#include "physics/physai.h"

void phys_pre_sub(u32 car)
{
    f32 fact = (LDF(car + 0x3D0) + 3.0f) * 0.25f;
    u32 params = LDUW(car + 0), tune = LDUW(car + 4);
    f32 gain = LDF(tune + 0x14);
    f32 up = gain * LDF(params + 0xAC) * fact;
    f32 down = gain * LDF(params + 0xB0) * fact;
    s16 cmd = LDH(car + 0x3F6);
    if (cmd == 0 || cmd == -1) {
        STH(car + 0x3F4, cmd);
        return;
    }
    s16 gear = LDH(car + 0x3F4);
    if (gear == 0 || gear == -1)
        pp_call_v(0x800E313Cu, "iff", "gear_from_rest", 3, pp_ai(car), pp_af(up), pp_af(down));
    if (LDF(car + 0x408) > up)
        pp_call_v(0x800E30F4u, "i", "gear_up", 1, pp_ai(car));
    if (LDF(car + 0x408) < down)
        pp_call_v(0x800E30ACu, "i", "gear_down", 1, pp_ai(car));
}

/*
 * phys_pre_sub — automatic gear selection.
 *
 * Called from the pre-phase when car+0xA is set. factor = (throttle car+0x3D0 + 3)
 * / 4; the upshift and downshift engine speeds are tune+0x14 times params+0xAC (and
 * +0xB0) times factor. If the commanded gear car+0x3F6 is 0 or -1 it is copied to
 * car+0x3F4. Otherwise, from neutral or reverse it picks a gear with find_best_gear;
 * engine speed (car+0x408) above the upshift speed calls upshift and below the
 * downshift speed calls downshift.
 *
 * ROM: 0x800E31D4 (248 bytes)
 */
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
        pp_call_v(0x800E313Cu, "iff", "find_best_gear", 3, pp_ai(car), pp_af(up), pp_af(down));
    if (LDF(car + 0x408) > up)
        pp_call_v(0x800E30F4u, "i", "upshift", 1, pp_ai(car));
    if (LDF(car + 0x408) < down)
        pp_call_v(0x800E30ACu, "i", "downshift", 1, pp_ai(car));
}

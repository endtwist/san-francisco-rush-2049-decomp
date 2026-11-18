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
#include "rom_calls.h"
#include "records.h"

void phys_pre_sub(u32 car)
{
    f32 fact = (LDR(Car, car, throttle) + 3.0f) * 0.25f;
    u32 params = LDUW(car + 0), tune = LDUW(car + 4);
    f32 gain = LDR(snd_priority_tree_5256, tune, gain);
    f32 up = gain * LDR(snd_priority_tree_1672, params, up_rate) * fact;
    f32 down = gain * LDR(snd_priority_tree_1672, params, down_rate) * fact;
    s16 cmd = LDR(Car, car, command_gear);
    if (cmd == 0 || cmd == -1) {
        STR(Car, car, gear_3f4, cmd);
        return;
    }
    s16 gear = LDR(Car, car, gear_3f4);
    if (gear == 0 || gear == -1)
        find_best_gear(car, up, down);
    if (LDR(Car, car, engine_rpm) > up)
        upshift(car);
    if (LDR(Car, car, engine_rpm) < down)
        downshift(car);
}

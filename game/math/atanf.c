/*
 * atanf — arctangent of a float (libm atanf).
 *
 * Odd function: for a positive argument it returns atanf_pos(x), otherwise
 * -atanf_pos(-x).
 *
 * ROM: 0x8008C720 (72 bytes)
 */
#include "native/types.h"

f32 atanf_pos(f32 x);
f32 pp_atanf(f32 x);

f32 pp_atanf(f32 x)
{
    if (x > 0.0f)
        return atanf_pos(x);
    return -atanf_pos(-x);
}

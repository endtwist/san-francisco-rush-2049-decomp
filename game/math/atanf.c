/*
 * atanf — arctangent of a float (libm atanf).
 *
 * Odd function: for a positive argument it returns atanf_pos(x), otherwise
 * -atanf_pos(-x).
 *
 * ROM: 0x8008C720 (72 bytes)
 */
#include "pp_rt.h"

f32 atanf_pos(f32 arg0);

f32 pp_atanf(f32 arg0);

/* atanf @ 0x8008C720 */
f32 pp_atanf(f32 arg0)
{
    {
        if (arg0 > 0.0f)
            {
                return atanf_pos(arg0);
            }
        return -atanf_pos(-arg0);
    }
}

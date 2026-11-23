/*
 * sndPitchUpOne — MusyX: raises a pitch value by one semitone (multiplies by
 * the constant at 0x8002D924, about 1.0594631).
 *
 * ROM: 0x8001E440 (204 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

u16 pp_sndPitchUpOne(u16 value);

u16 pp_sndPitchUpOne(u16 value)
{
    {
        return (u16)pp_f2i_u32((f32)value * semitone_ratio);
    }
}

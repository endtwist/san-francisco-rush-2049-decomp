/*
 * s3d_clamp_14bit — MusyX 3D sound: limits a value to 0x3FFF.
 *
 * ROM: 0x8001CCC0 (28 bytes)
 */
#include "pp_rt.h"

u16 pp_s3d_clamp_14bit(u32 value);

u16 pp_s3d_clamp_14bit(u32 value)
{
    if (value > 16383) {
        return 16383;
    }
    return (u16)value;
}

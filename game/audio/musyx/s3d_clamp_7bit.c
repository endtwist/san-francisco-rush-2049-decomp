/*
 * s3d_clamp_7bit — MusyX 3D sound: limits a byte to 127.
 *
 * ROM: 0x8001CC9C (36 bytes)
 */
#include "pp_rt.h"

u8 pp_s3d_clamp_7bit(u8 value);

u8 pp_s3d_clamp_7bit(u8 value)
{
    if (value > 127)
        return 127;
    return value;
}

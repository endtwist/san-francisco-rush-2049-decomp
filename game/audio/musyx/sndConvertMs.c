/*
 * sndConvertMs — MusyX: converts the millisecond time stored at `time` to
 * 24.8 fixed point in place (multiplies by 256).
 *
 * ROM: 0x8001E930 (16 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_sndConvertMs(u32 *time);

void pp_sndConvertMs(u32 *time)
{
    *time = *time * 256u;
}

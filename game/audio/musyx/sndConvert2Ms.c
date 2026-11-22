/*
 * sndConvert2Ms — MusyX: converts a 24.8 fixed-point time to milliseconds
 * (divides by 256).
 *
 * ROM: 0x8001E9A0 (16 bytes)
 */
#include "pp_rt.h"

u32 pp_sndConvert2Ms(u32 time);

u32 pp_sndConvert2Ms(u32 time)
{
    return pp_div_u32(time, 256u);
}

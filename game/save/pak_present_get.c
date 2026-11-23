/*
 * pak_present_get — returns whether a port has a pak (the has_pak flag pak_poll stores at the end of each poll).
 *
 * A port outside 0 to 3 returns 0.
 *
 * ROM: 0x800A361C (36 bytes)
 */
#include "native/types.h"

s8 pp_pak_present_get(s32 port);

s8 pp_pak_present_get(s32 port)
{
    if (((u32)port >> 2) != 0) {   /* the four ports are 0 to 3 */
        return 0;
    }
    return paks[port].has_pak;
}

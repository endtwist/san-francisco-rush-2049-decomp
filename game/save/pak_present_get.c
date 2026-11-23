/*
 * pak_present_get — returns byte 0 of a port's pak record.
 *
 * Reads the first byte of the 772-byte record for port arg0 at
 * 0x80144030, the flag pak_poll writes there at the end of each poll.
 *
 * ROM: 0x800A361C (36 bytes)
 * Native: paks[port].has_pak; a port outside 0 to 3 returns 0 (the original read whatever lay after the table).
 */
#include "pp_rt.h"
#include "native/types.h"

s8 pp_pak_present_get(s32 port);

s8 pp_pak_present_get(s32 port)
{
    if (((u32)port >> 2) != 0) {   /* the four ports are 0 to 3 */
        return 0;
    }
    return paks[port].has_pak;
}

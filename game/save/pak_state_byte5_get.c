/*
 * pak_state_byte5_get — returns the faulted flag of a port's pak record.
 *
 * pak_poll sets it when the error box answers with "leave the pak unused" and clears it when the pak is removed; pak_state_reset
 * keeps it across a reset. A port outside 0 to 3 returns 0.
 *
 * ROM: 0x800A35F8 (36 bytes)
 */
#include "native/types.h"

s8 pp_pak_state_byte5_get(s32 port);

s8 pp_pak_state_byte5_get(s32 port)
{
    if (((u32)port >> 2) != 0) {   /* the four ports are 0 to 3 */
        return 0;
    }
    return paks[port].faulted;
}

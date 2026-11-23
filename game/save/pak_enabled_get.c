/*
 * pak_enabled_get — returns the "enabled" byte of a controller's pak record.
 *
 * A port outside 0 to 3 returns 0.
 *
 * ROM: 0x800A1A3C (36 bytes)
 */
#include "native/types.h"

s8 pp_pak_enabled_get(s32 port);

s8 pp_pak_enabled_get(s32 port)
{
    if (((u32)port >> 2) != 0) {   /* the four ports are 0 to 3 */
        return 0;
    }
    return paks[port].enabled;
}

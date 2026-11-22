/*
 * rom_addr_to_pi — converts a ROM offset to a cartridge PI address.
 *
 * Returns (addr & 0x0FFFFFFF) | 0xB0000000.
 *
 * ROM: 0x8010FD60 (28 bytes)
 */
#include "pp_rt.h"

s32 pp_rom_addr_to_pi(s32 arg0);

/* rom_addr_to_pi @ 0x8010FD60 */
s32 pp_rom_addr_to_pi(s32 arg0)
{
    {
        return (s32)((u32)(arg0 & 268435455) | 2952790016u);
    }
}

/*
 * rom_addr_to_pi — converts a ROM offset to a cartridge PI address.
 *
 * Returns (addr & 0x0FFFFFFF) | 0xB0000000.
 *
 * ROM: 0x8010FD60 (28 bytes)
 */
#include "native/types.h"

s32 pp_rom_addr_to_pi(s32 arg0);

s32 pp_rom_addr_to_pi(s32 arg0)
{
    return (s32)((u32)(arg0 & 0x0FFFFFFF) | 0xB0000000u);
}

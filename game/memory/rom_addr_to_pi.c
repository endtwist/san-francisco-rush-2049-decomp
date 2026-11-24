/*
 * rom_addr_to_pi — converts a ROM offset to a cartridge PI address.
 *
 * Returns (addr & 0x0FFFFFFF) | 0xB0000000.
 *
 * ROM: 0x8010FD60 (28 bytes)
 */
#include "native/types.h"

s32 pp_rom_addr_to_pi(s32 offset);

s32 pp_rom_addr_to_pi(s32 offset)
{
    return (s32)((u32)(offset & 0x0FFFFFFF) | 0xB0000000u);
}

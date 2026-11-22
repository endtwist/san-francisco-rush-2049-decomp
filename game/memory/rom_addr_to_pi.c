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

PPRet pp_thunk_rom_addr_to_pi(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_rom_addr_to_pi((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_rom_addr_to_pi = { "rom_addr_to_pi", 0x8010FD60u, "i", 'i', 32, pp_thunk_rom_addr_to_pi, 'g' };

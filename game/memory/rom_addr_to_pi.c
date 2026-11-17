/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : rom_addr_to_pi
 *   ROM addr : 0x8010FD60   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8010FD60.c (byte-matched; lock src/blob/func_8010FD60.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/rom_addr_to_pi.c (see docs/058). */
#include "pp_rt.h"

s32 pp_rom_addr_to_pi(s32 arg0);

/* rom_addr_to_pi @ 0x8010FD60: mechanically ported by port.py */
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

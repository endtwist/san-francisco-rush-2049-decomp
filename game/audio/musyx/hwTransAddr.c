/*
 * hwTransAddr — MusyX hardware layer: translates a sample data address.
 *
 * Addresses whose top byte is 0x80 or 0xB0 are returned unchanged; any other
 * address is passed through the translation callback stored at 0x80038014.
 *
 * ROM: 0x80014CAC (72 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_hwTransAddr(u32 address);

u32 pp_hwTransAddr(u32 address)
{
    {
        u32 region;
        region = address & 4278190080u;
        if (region != 2147483648u && region != 2952790016u)
            {
                address = pp_call_i(LD(g_hw.addr_translate_fn), "i", "indirect", 1, pp_ai(address));
            }
        return address;
    }
}

PPRet pp_thunk_hwTransAddr(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_hwTransAddr(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hwTransAddr = { "hwTransAddr", 0x80014CACu, "i", 'i', 32, pp_thunk_hwTransAddr, 'g' };

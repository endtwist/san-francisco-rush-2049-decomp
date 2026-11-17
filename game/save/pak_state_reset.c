/*
 * pak_state_reset — clears a port's pak record.
 *
 * Zeroes the 772-byte record for `port` at 0x80144030 but keeps its
 * byte 5.
 *
 * ROM: 0x800A3724 (88 bytes)
 */
#include "pp_rt.h"

void pp_pak_state_reset(u8 port);

void pp_pak_state_reset(u8 port)
{
    {
        u32 controller = 0x80144030u + port * 772u;
        s8 saved = pp_ld_s8(controller + 5 /*Controller.saved*/);
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(controller), pp_ai(0), pp_ai(772u));
        pp_st_s8(controller + 5 /*Controller.saved*/, saved);
    }
}

PPRet pp_thunk_pak_state_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_state_reset((u8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_state_reset = { "pak_state_reset", 0x800A3724u, "i", 'v', 32, pp_thunk_pak_state_reset, 'g' };

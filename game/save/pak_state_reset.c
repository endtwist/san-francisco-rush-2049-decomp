/*
 * pak_state_reset — clears a port's pak record.
 *
 * Zeroes the 772-byte record for `port` at 0x80144030 but keeps its
 * byte 5.
 *
 * ROM: 0x800A3724 (88 bytes)
 * Native: the port record is paks[port] (a port outside the four is a fault); every member of it (the 772 bytes) is cleared with memset, byte 5 (retained_5) is kept.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_pak_state_reset(u8 port);

void pp_pak_state_reset(u8 port)
{
    PakState *controller = &NAT_AT(paks, port);
    s8 saved = controller->retained_5;

    memset(controller, 0, sizeof *controller);
    controller->retained_5 = saved;
}

PPRet pp_thunk_pak_state_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_state_reset((u8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_state_reset = { "pak_state_reset", 0x800A3724u, "i", 'v', 32, pp_thunk_pak_state_reset, 'g' };

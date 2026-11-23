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
    s8 saved = controller->faulted;

    memset(controller, 0, sizeof *controller);
    controller->faulted = saved;
}

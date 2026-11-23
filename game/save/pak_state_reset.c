/*
 * pak_state_reset — clears a port's pak record.
 *
 * Zeroes every member of the record for `port` but keeps the faulted flag. A port outside the four is a fault.
 *
 * ROM: 0x800A3724 (88 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

void pp_pak_state_reset(u8 port);

void pp_pak_state_reset(u8 port)
{
    PakState *controller = &NAT_AT(paks, port);
    s8 saved = controller->faulted;

    memset(controller, 0, sizeof *controller);
    controller->faulted = saved;
}

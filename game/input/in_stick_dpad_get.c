/*
 * in_stick_dpad_get — reads the per-port "stick also drives the d-pad" flag.
 *
 * With a port number returns the s8 at 0x80149B74 + port. With -1 returns 1 only if all four ports' flags are set,
 * otherwise 0.
 *
 * ROM: 0x800DDEA4 (132 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "input/input.h"

s8 in_stick_dpad_get(s32 port);

s8 in_stick_dpad_get(s32 port)
{
    s32 i;
    if (port == -1) {
        for (i = 0; i < 4; i++) {
            if (stick_dpad[i].enabled == 0) {
                return 0;
            }
        }
        return 1;
    }
    return stick_dpad[NAT_IDX(port, 4)].enabled;
}

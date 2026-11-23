/*
 * pak_state_byte6_get — returns byte 6 of a port's pak record.
 *
 * Byte 6 is set by pak_poll when osMotorInit succeeds on the port, that
 * is when a Rumble Pak is present; rumble_thread_main tests it to drive the
 * motor.
 *
 * ROM: 0x80094FC4 (36 bytes)
 * Native: paks[port].rumble_pak; a port outside 0 to 3 returns 0 (the original read whatever lay after the table).
 */
#include "pp_rt.h"
#include "native/types.h"

s8 pp_pak_state_byte6_get(s32 port);

s8 pp_pak_state_byte6_get(s32 port)
{
    if (((u32)port >> 2) != 0) {   /* the four ports are 0 to 3 */
        return 0;
    }
    return paks[port].rumble_pak;
}

/*
 * pak_state_byte6_get — returns the rumble_pak flag of a port's pak record.
 *
 * pak_poll sets it when osMotorInit succeeds on the port, that is when a Rumble Pak is present; rumble_thread_main tests it to drive
 * the motor. A port outside 0 to 3 returns 0.
 *
 * ROM: 0x80094FC4 (36 bytes)
 */
#include "native/types.h"

s8 pp_pak_state_byte6_get(s32 port);

s8 pp_pak_state_byte6_get(s32 port)
{
    if (((u32)port >> 2) != 0) {   /* the four ports are 0 to 3 */
        return 0;
    }
    return paks[port].rumble_pak;
}

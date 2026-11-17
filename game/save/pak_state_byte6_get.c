/*
 * pak_state_byte6_get — returns byte 6 of a port's pak record.
 *
 * Byte 6 is set by pak_poll when osMotorInit succeeds on the port, that
 * is when a Rumble Pak is present; rumble_thread_main tests it to drive the
 * motor.
 *
 * ROM: 0x80094FC4 (36 bytes)
 */
#include "pp_rt.h"

s8 pp_pak_state_byte6_get(s32 arg0);

s8 pp_pak_state_byte6_get(s32 arg0)
{
    {
        return pp_ld_s8(0x80144036u + (u32)(arg0 * 772) * 1u);
    }
}

PPRet pp_thunk_pak_state_byte6_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_pak_state_byte6_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_state_byte6_get = { "pak_state_byte6_get", 0x80094FC4u, "i", 'i', 8, pp_thunk_pak_state_byte6_get, 'g' };

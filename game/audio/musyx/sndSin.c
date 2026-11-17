/*
 * sndSin — MusyX: sine of a 12-bit phase (4096 steps per cycle).
 *
 * Reads a 1024-entry quarter-wave table of s16 values at 0x8002CC54,
 * mirroring and negating it for the other three quarters.
 *
 * ROM: 0x8001E7BC (168 bytes)
 */
#include "pp_rt.h"

s16 pp_sndSin(u16 phase);

s16 pp_sndSin(u16 phase)
{
    {
        phase = (u16)(phase & 4095);
        if (phase < 1024)
            {
                return pp_ld_s16(0x8002CC54u + phase * 2u);
            }
        if (phase < 2048)
            {
                return pp_ld_s16(0x8002CC54u + (u32)(1023 - (phase & 1023)) * 2u);
            }
        if (phase < 3072)
            {
                return (s16)-pp_ld_s16(0x8002CC54u + (u32)(phase & 1023) * 2u);
            }
        return (s16)-pp_ld_s16(0x8002CC54u + (u32)(1023 - (phase & 1023)) * 2u);
    }
}

PPRet pp_thunk_sndSin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_sndSin((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sndSin = { "sndSin", 0x8001E7BCu, "i", 'i', 16, pp_thunk_sndSin, 'g' };

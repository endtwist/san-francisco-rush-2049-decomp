/*
 * hwSetVolume — MusyX hardware layer: sets a voice's mix gains.
 *
 * Passes volume, pan, span and the auxiliary send to hw_volume_calc(), which
 * writes the four gain fields (offsets 64 to 70) of the voice record.
 *
 * ROM: 0x80014A74 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hwSetVolume(s32 index, u32 volume, u32 pan, u32 span, u32 aux);

void pp_hwSetVolume(s32 index, u32 volume, u32 pan, u32 span, u32 aux)
{
    AudioState *voice = MX_VOICE(index);
    hw_volume_calc(MX_ADDR(&voice->value42), MX_ADDR(&voice->value40), volume, pan, span, MX_ADDR(&voice->value44), aux, MX_ADDR(&voice->value46));
}

PPRet pp_thunk_hwSetVolume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwSetVolume((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_hwSetVolume = { "hwSetVolume", 0x80014A74u, "iiiii", 'v', 32, pp_thunk_hwSetVolume, 'g' };

/*
 * hwSetVolume — MusyX hardware layer: sets a voice's mix gains.
 *
 * Passes volume, pan, span and the auxiliary send to hw_volume_calc(), which
 * writes the four gain fields (offsets 64 to 70) of the voice record.
 *
 * ROM: 0x80014A74 (124 bytes)
 */
#include "pp_rt.h"

void pp_hwSetVolume(s32 index, u32 volume, u32 pan, u32 span, u32 aux);

void pp_hwSetVolume(s32 index, u32 volume, u32 pan, u32 span, u32 aux)
{
    {
        u32 slot;
        slot = pp_ld_u32(0x80038294u) + (u32)index * 104u;
        pp_call_v(0x8001E0E0u, "iiiiiiii", "hw_volume_calc", 8, pp_ai(slot + 66 /*AudioState.value42*/), pp_ai(slot + 64 /*AudioState.value40*/), pp_ai(volume), pp_ai(pan), pp_ai(span), pp_ai(slot + 68 /*AudioState.value44*/), pp_ai(aux), pp_ai(slot + 70 /*AudioState.value46*/));
    }
}

PPRet pp_thunk_hwSetVolume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwSetVolume((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_hwSetVolume = { "hwSetVolume", 0x80014A74u, "iiiii", 'v', 32, pp_thunk_hwSetVolume, 'g' };

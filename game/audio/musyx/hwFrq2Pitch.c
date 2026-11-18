/*
 * hwFrq2Pitch — MusyX hardware layer: converts a sample rate to a voice
 * pitch step.
 *
 * Returns rate * 4096 / output rate (the output rate is the s32 at
 * 0x8004F800) as an unsigned Q12 value, so a sample played at the output
 * rate gives 0x1000.
 *
 * ROM: 0x80014D30 (208 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_hwFrq2Pitch(u32 rate);

u32 pp_hwFrq2Pitch(u32 rate)
{
    {
        return pp_f2i_u32(((f32)rate * 4096.0f) / (f32)LD(g_synth.mixer_rate));
    }
}

PPRet pp_thunk_hwFrq2Pitch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_hwFrq2Pitch(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hwFrq2Pitch = { "hwFrq2Pitch", 0x80014D30u, "i", 'i', 32, pp_thunk_hwFrq2Pitch, 'g' };

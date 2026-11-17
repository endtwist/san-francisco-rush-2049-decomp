/*
 * hw_voice_quick_release — MusyX hardware layer: shortens a voice's release
 * time to 20 and, if `release` is set, starts the envelope release at once.
 *
 * ROM: 0x8001489C (92 bytes)
 */
#include "pp_rt.h"

void pp_hw_voice_quick_release(s32 index, u8 release);

void pp_hw_voice_quick_release(s32 index, u8 release)
{
    {
        pp_st_u16(pp_ld_u32(0x80038294u) + (u32)index * 104u + 40 /*AudioSlot.release_count*/, 20);
        if (release)
            {
                pp_call_v(0x80011A3Cu, "i", "hw_env_release", 1, pp_ai(pp_ld_u32(0x80038294u) + (u32)index * 104u));
            }
    }
}

PPRet pp_thunk_hw_voice_quick_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voice_quick_release((s32)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voice_quick_release = { "hw_voice_quick_release", 0x8001489Cu, "ii", 'v', 32, pp_thunk_hw_voice_quick_release, 'g' };

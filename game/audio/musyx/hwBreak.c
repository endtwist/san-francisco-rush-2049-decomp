/*
 * hwBreak — MusyX hardware layer: stops a voice at once.
 *
 * If the voice (104-byte record, indexed by `index`) is active it is made
 * inactive and flagged release-pending. Does nothing for an inactive voice.
 *
 * ROM: 0x80014AF0 (76 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hwBreak(s32 index);

void pp_hwBreak(s32 index)
{
    {
        if (pp_ld_u8(LD(g_hw.voice_slots) + (u32)index * 104u + 0 /*AudioState.active*/))
            {
                pp_st_u8(LD(g_hw.voice_slots) + (u32)index * 104u + 0 /*AudioState.active*/, 0);
                pp_st_u8(LD(g_hw.voice_slots) + (u32)index * 104u + 97 /*AudioState.release_pending*/, 1);
            }
    }
}

PPRet pp_thunk_hwBreak(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwBreak((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hwBreak = { "hwBreak", 0x80014AF0u, "i", 'v', 32, pp_thunk_hwBreak, 'g' };

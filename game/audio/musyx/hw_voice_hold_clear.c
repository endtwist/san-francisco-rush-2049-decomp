/*
 * hw_voice_hold_clear — MusyX hardware layer: clears a voice's key-held flag
 * (offset 1), so the next envelope update releases it.
 *
 * ROM: 0x800149DC (40 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hw_voice_hold_clear(s32 index);

void pp_hw_voice_hold_clear(s32 index)
{
    {
        pp_st_u8(LD(g_hw.voice_slots) + (u32)index * 104u + 1 /*AudioState.pending*/, 0);
    }
}

PPRet pp_thunk_hw_voice_hold_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voice_hold_clear((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voice_hold_clear = { "hw_voice_hold_clear", 0x800149DCu, "i", 'v', 32, pp_thunk_hw_voice_hold_clear, 'g' };

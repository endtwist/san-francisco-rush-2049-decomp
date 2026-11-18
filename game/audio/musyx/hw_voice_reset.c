/*
 * hw_voice_reset — MusyX hardware layer: clears a voice record.
 *
 * Marks the voice inactive, stores `flags`, sets the pitch step to 4096 and
 * the key-held flag, and zeroes the two groups of four gain fields (offsets
 * 24 and 64).
 *
 * ROM: 0x80011C1C (104 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "records.h"

void pp_hw_voice_reset(u16 index, u16 flags);

void pp_hw_voice_reset(u16 index, u16 flags)
{
    {
        u32 audio;
        audio = LD(g_hw.voice_slots) + index * 104u;
        STR(heap_8010FC80_3328, audio, active, 0);
        pp_st_u16(audio + 2 /*AudioState.flags*/, flags);
        STR(heap_8010FC80_3328, audio, rate, 4096);
        STR(heap_8010FC80_3328, audio, held, 1);
        pp_st_u16(audio + 24 /*AudioState.fields18*/ + 0 * 2u, 0);
        pp_st_u16(audio + 24 /*AudioState.fields18*/ + 1 * 2u, 0);
        pp_st_u16(audio + 24 /*AudioState.fields18*/ + 2 * 2u, 0);
        pp_st_u16(audio + 24 /*AudioState.fields18*/ + 3 * 2u, 0);
        pp_st_u16(audio + 64 /*AudioState.fields40*/ + 0 * 2u, 0);
        pp_st_u16(audio + 64 /*AudioState.fields40*/ + 1 * 2u, 0);
        pp_st_u16(audio + 64 /*AudioState.fields40*/ + 2 * 2u, 0);
        pp_st_u16(audio + 64 /*AudioState.fields40*/ + 3 * 2u, 0);
    }
}

PPRet pp_thunk_hw_voice_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voice_reset((u16)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voice_reset = { "hw_voice_reset", 0x80011C1Cu, "ii", 'v', 32, pp_thunk_hw_voice_reset, 'g' };

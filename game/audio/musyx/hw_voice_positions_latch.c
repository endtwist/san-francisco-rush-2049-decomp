/*
 * hw_voice_positions_latch — MusyX hardware layer: latches the play
 * positions.
 *
 * For each active voice copies the previous integer position (offset 16) to
 * offset 20 and stores the current position (the double at offset 8) as an
 * integer at offset 16. hwGetPos() returns the older one.
 *
 * ROM: 0x80013C84 (236 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hw_voice_positions_latch(void);

void pp_hw_voice_positions_latch(void)
{
    {
        s32 i;
        for (i = 0; i < LD(g_hw.voice_count); i++)
            {
                if (pp_ld_u8(LD(g_hw.voice_slots) + (u32)i * 104u + 0 /*AudioState.active*/) != 0)
                    {
                        pp_st_u32(LD(g_hw.voice_slots) + (u32)i * 104u + 20 /*AudioState.position*/, pp_ld_u32(LD(g_hw.voice_slots) + (u32)i * 104u + 16 /*AudioState.current*/));
                        pp_st_u32(LD(g_hw.voice_slots) + (u32)i * 104u + 16 /*AudioState.current*/, pp_f2i_u32(pp_ld_f64(LD(g_hw.voice_slots) + (u32)i * 104u + 8 /*AudioState.sample_position*/)));
                    }
            }
    }
}

PPRet pp_thunk_hw_voice_positions_latch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voice_positions_latch();
    return r;
}
const PPPortInfo pp_info_hw_voice_positions_latch = { "hw_voice_positions_latch", 0x80013C84u, "", 'v', 32, pp_thunk_hw_voice_positions_latch, 'g' };

/*
 * hw_voice_positions_latch — MusyX hardware layer: latches the play
 * positions.
 *
 * For each active voice copies the previous integer position (offset 16) to
 * offset 20 and stores the current position (the double at offset 8) as an
 * integer at offset 16. pp_hwGetPos() returns the older one.
 *
 * ROM: 0x80013C84 (236 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
u32 pp_hwGetPos(s32 index);

void pp_hw_voice_positions_latch(void);

void pp_hw_voice_positions_latch(void)
{
    s32 i;
    for (i = 0; i < hw.voice_count; i++) {
        AudioState *voice = MX_VOICE(i);
        if (voice->active != 0) {
            voice->position14 = voice->current;
            voice->current = pp_f2i_u32(voice->position);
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

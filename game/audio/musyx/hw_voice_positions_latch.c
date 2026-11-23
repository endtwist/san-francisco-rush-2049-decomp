/*
 * hw_voice_positions_latch — MusyX hardware layer: latches the play
 * positions.
 *
 * For each active voice copies the current integer position (current) to
 * position14 and stores the new position (the double `position`) as an
 * integer in current. pp_hwGetPos() returns the older one (position14).
 *
 * ROM: 0x80013C84 (236 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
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

/*
 * hw_voice_positions_latch — MusyX hardware layer: latches the play
 * positions.
 *
 * For each active voice copies the current integer position (current) to
 * previous_position and stores the new position (the double `position`) as an
 * integer in current. pp_hwGetPos() returns the older one (previous_position).
 *
 * ROM: 0x80013C84 (236 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_hw_voice_positions_latch(void)
{
    s32 i;
    for (i = 0; i < hw.voice_count; i++) {
        AudioState *voice = MX_VOICE(i);
        if (voice->active != 0) {
            voice->previous_position = voice->current;
            voice->current = pp_f2i_u32(voice->position);
        }
    }
}

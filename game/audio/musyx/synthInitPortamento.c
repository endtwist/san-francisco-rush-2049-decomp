/*
 * synthInitPortamento — MusyX: resets a voice's portamento state.
 *
 * Unless flag 0x80000 is set, the current glide value (glide) is
 * cleared or taken from the stored one (portamento_time), depending on the mode
 * (portamento_mode) and flag 0x2000, and the start pitch is set to the last note
 * shifted left by 16. If the voice has a MIDI channel, the channel's
 * portamento flag is set.
 *
 * ROM: 0x80019BE4 (168 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void pp_synthInitPortamento(VoiceState *state)
{
    if (!(state->flags & 0x80000)) {
        if (state->portamento_mode == 1) {
            if (!(state->flags & 0x2000)) {
                state->glide = 0;
            } else {
                state->glide = state->portamento_time;
            }
        } else {
            state->glide = state->portamento_time;
        }
        state->pitch = (u32)state->original_key << 16;
    }
    if (state->channel != 255) {
        pp_synth_porta_flag_set(state->channel, state->set, 1);
    }
}

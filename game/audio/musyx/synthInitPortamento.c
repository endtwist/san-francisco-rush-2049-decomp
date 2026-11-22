/*
 * synthInitPortamento — MusyX: resets a voice's portamento state.
 *
 * Unless flag 0x80000 is set, the current glide value (offset 0x8C) is
 * cleared or taken from the stored one (offset 0x90), depending on the mode
 * (offset 0x98) and flag 0x2000, and the start pitch is set to the last note
 * shifted left by 16. If the voice has a MIDI channel, the channel's
 * portamento flag is set.
 *
 * ROM: 0x80019BE4 (168 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_synth_porta_flag_set(u8 channel, u8 set, u8 value);

void pp_synthInitPortamento(VoiceState *state);

void pp_synthInitPortamento(VoiceState *state)
{
    if (!(state->flags & 524288)) {
        if (state->state98 == 1) {
            if (!(state->flags & 8192)) {
                state->glide = 0;
            } else {
                state->glide = state->stored90;
            }
        } else {
            state->glide = state->stored90;
        }
        state->pitch = (u32)state->original_key << 16;
    }
    if (state->channel != 255) {
        pp_synth_porta_flag_set(state->channel, state->set, 1);
    }
}

PPRet pp_thunk_synthInitPortamento(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synthInitPortamento((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_synthInitPortamento = { "synthInitPortamento", 0x80019BE4u, "i", 'v', 32, pp_thunk_synthInitPortamento, 'g' };

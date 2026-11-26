/*
 * synth_portamento_apply — MusyX synth: applies note gliding to a pitch.
 *
 * If the voice's glide flag (0x800) is set and the glide has time left,
 * moves the glide's current pitch (pitch) toward `target` by a share
 * proportional to the tick step over the remaining time (glide to
 * portamento_time) and returns it; once it reaches the target the target itself is
 * returned. Without the flag the target is returned unchanged.
 *
 * ROM: 0x80019AD4 (272 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u32 pp_synth_portamento_apply(VoiceState *state, u32 target)
{
    s32 duration;
    u32 previous;
    u32 start;
    u32 end;
    if (state->flags & 0x800) {
        end = state->portamento_time;
        start = state->glide;
        duration = (s32)((end - start) >> 8);
        if (duration > 0) {
            previous = state->pitch;
            state->pitch += (u32)pp_div_s32((s32)(synth_frame_ticks * (u32)((s32)(target - state->pitch) >> 8)), duration);
            if ((previous < target && state->pitch < target) || (previous > target && state->pitch > target)) {
                target = state->pitch;
                state->glide = start + synth_frame_ticks;
            } else {
                state->glide = end;
            }
        }
    }
    return target;
}

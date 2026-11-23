/*
 * snd_priority_calc — computes the sort priority of a sound node.
 *
 * Starts from the node's base_priority and adds (1.0 - pos_x, the level) * 80, rounded. If the node is looped it then adds 8. Otherwise, if
 * base_priority is nonzero, the start time is not negative and the state is 2, it adds the time since the start in quarter units of the sound
 * clock (clock, which wraps at 14400.0). sound_frame_update stores the result as the key of the priority tree.
 *
 * ROM: 0x80098710 (216 bytes)
 */
#include "native/types.h"

s32 pp_snd_priority_calc(SndNode *record);

/* Time since `start` on the sound clock (wraps at 14400.0), divided by `divisor`. */
static f32 clock_elapsed_scaled(f32 start, f32 divisor)
{
    f32 now = clock;
    if (clock < start)
        now = clock + 1.44e4f;
    return (now - start) / divisor;
}

s32 pp_snd_priority_calc(SndNode *record)
{
    s32 result;
    result = record->base_priority;
    result = pp_f2i_s32((f32)result + (1.0f - record->pos_x) * 8.0e1f);
    if (record->looped) {
        result = result + 8;
    } else if (record->base_priority && record->start >= 0.0f && record->state_s32 == 2) {
        result = (s32)((f32)result + clock_elapsed_scaled(record->start, 0.25f));
    }
    return result;
}

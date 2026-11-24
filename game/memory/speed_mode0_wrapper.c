/*
 * speed_mode0_wrapper — calls snd_master_volume_queue with its last two arguments fixed.
 *
 * Calls snd_master_volume_queue(blend, amount, 1, 0), which queues a type-10 sound command (blend
 * clamped to 0..1, amount floored at 0) on the sound queue under the sound lock.
 *
 * ROM: 0x800C92DC (88 bytes)
 */
#include "native/types.h"
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);

void pp_speed_mode0_wrapper(f32 blend, f32 amount);

void pp_speed_mode0_wrapper(f32 blend, f32 amount)
{
    pp_snd_master_volume_queue(blend, amount, 1, 0);
}

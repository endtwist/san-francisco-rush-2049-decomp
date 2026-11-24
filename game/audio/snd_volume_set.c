/*
 * snd_volume_set — sets the volume of a sound handle.
 *
 * Under the sound command lock it calls snd_params_set with the volume clamped to 0..1 and the other three parameters unchanged (-2.0), which
 * posts sound command 4 if the value differs from the current one.
 *
 * ROM: 0x80091E5C (216 bytes)
 */
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat_host.h"

void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w);   /* audio/snd_params_set.c */

void pp_snd_volume_set(s32 h, f32 opacity)
{
    nat_snd_lock_take();
    pp_snd_params_set(h, opacity < 0.0f ? 0.0f : (opacity > 1.0f ? 1.0f : opacity), -2.0f, -2.0f, -2.0f);
    nat_snd_lock_give();
}

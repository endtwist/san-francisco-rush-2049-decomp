/*
 * sfx_flag_set_effects_volume — sets a flag byte and sends a speed command to the sound command queue.
 *
 * Despite its name it does not wait for a retrace. It stores `flag` in the byte at
 * 0x8010FFC0 and calls snd_master_volume_queue with blend = 0 when the flag is set, otherwise the signed byte
 * at 0x80146115 divided by 10, the amount at 0x801247EC and the two flags 0 and 1. snd_master_volume_queue
 * (file-private copy, ROM 0x800C9210) takes the queue lock 0x80142728, allocates a sound
 * command, fills it as type 10 (blend clamped to 0..1, amount floored at 0, the two flag
 * bytes) and sends it to the command queue at 0x801427A8.
 *
 * ROM: 0x800FB234 (148 bytes)  sfx_flag_set_effects_volume
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);
void pp_sfx_flag_set_effects_volume(s32 flag);

void pp_sfx_flag_set_effects_volume(s32 flag)
{
    f32 blend;

    sfx_enable.unk_0 = (s8)flag;
    blend = flag ? 0.0f : (f32)options.sfx_volume / 1.0e1f;
    pp_snd_master_volume_queue(blend, unk_801247EC, 0, 1);
}

PPRet pp_thunk_sfx_flag_set_effects_volume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sfx_flag_set_effects_volume((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sfx_flag_set_effects_volume = { "sfx_flag_set_effects_volume", 0x800FB234u, "i", 'v', 32, pp_thunk_sfx_flag_set_effects_volume, 'g' };

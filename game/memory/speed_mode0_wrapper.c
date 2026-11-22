/*
 * speed_mode0_wrapper — calls snd_master_volume_queue with its last two arguments fixed.
 *
 * Calls pp_snd_master_volume_queue(blend, amount, 1, 0), which queues a type-10 sound command
 * (blend clamped to 0..1, amount floored at 0) on the sound queue at
 * 0x801427A8 under the lock at 0x80142728 (the callee snd_master_volume_queue, 0x800C9210).
 *
 * ROM: 0x800C92DC (88 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);

void pp_speed_mode0_wrapper(f32 blend, f32 amount);

void pp_speed_mode0_wrapper(f32 blend, f32 amount)
{
    pp_snd_master_volume_queue(blend, amount, 1, 0);
}

PPRet pp_thunk_speed_mode0_wrapper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_speed_mode0_wrapper(a[0].v.f, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_speed_mode0_wrapper = { "speed_mode0_wrapper", 0x800C92DCu, "ff", 'v', 32, pp_thunk_speed_mode0_wrapper, 'g' };

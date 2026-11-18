/*
 * hw_env_release — MusyX hardware layer: puts a voice's envelope into its
 * release phase.
 *
 * Sets the phase to 3, starts from the current level, aims for scale 0.0 and
 * takes the step count from the voice's release time (offset 40).
 *
 * ROM: 0x80011A3C (40 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_hw_env_release(heap_8010FC80_3328 *audio);

void pp_hw_env_release(heap_8010FC80_3328 *audio)
{
    audio->env_state = 3;
    audio->step = 0;
    audio->saved_value = audio->value;
    audio->scale = 0.0f;
    audio->count = audio->release_count;
}

PPRet pp_thunk_hw_env_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_env_release((heap_8010FC80_3328 *)nat_obj_at(NAT_SID_heap_8010FC80_3328, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hw_env_release = { "hw_env_release", 0x80011A3Cu, "i", 'v', 32, pp_thunk_hw_env_release, 'g' };

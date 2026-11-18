/*
 * hw_env_attack — MusyX hardware layer: puts a voice's envelope into its
 * attack phase.
 *
 * Sets the phase to 0 with the level at 0, target scale 1.0 and a step count
 * taken from the voice's attack time (offset 32).
 *
 * ROM: 0x80011A10 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_hw_env_attack(heap_8010FC80_3328 *audio);

void pp_hw_env_attack(heap_8010FC80_3328 *audio)
{
    audio->env_state = 0;
    audio->step = 0;
    audio->saved_value = 0.0f;
    audio->value = 0.0f;
    audio->count = audio->initial_count;
    audio->scale = 1.0f;
}

PPRet pp_thunk_hw_env_attack(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_env_attack((heap_8010FC80_3328 *)nat_obj_at(NAT_SID_heap_8010FC80_3328, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hw_env_attack = { "hw_env_attack", 0x80011A10u, "i", 'v', 32, pp_thunk_hw_env_attack, 'g' };

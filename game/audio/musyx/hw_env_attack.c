/*
 * hw_env_attack — MusyX hardware layer: puts a voice's envelope into its
 * attack phase.
 *
 * Sets the phase to 0 with the level at 0, target scale 1.0 and a step count
 * taken from the voice's attack time (initial_count).
 *
 * ROM: 0x80011A10 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_hw_env_attack(AudioState *audio);

void pp_hw_env_attack(AudioState *audio)
{
    audio->env_state = 0;
    audio->step = 0;
    audio->saved_value = 0.0f;
    audio->value = 0.0f;
    audio->count = audio->initial_count;
    audio->scale = 1.0f;
}

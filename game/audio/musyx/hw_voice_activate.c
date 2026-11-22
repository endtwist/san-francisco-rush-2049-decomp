/*
 * hw_voice_activate — MusyX hardware layer: starts a voice by putting its
 * envelope into the attack phase and marking it active.
 *
 * ROM: 0x80011C84 (84 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_hw_env_attack(AudioState *audio);

void pp_hw_voice_activate(u16 index);

void pp_hw_voice_activate(u16 index)
{
    AudioState *audio = MX_VOICE(index);
    pp_hw_env_attack(audio);
    audio->active = 1;
}

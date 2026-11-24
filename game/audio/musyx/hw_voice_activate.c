/*
 * hw_voice_activate — MusyX hardware layer: starts a voice by putting its
 * envelope into the attack phase and marking it active.
 *
 * ROM: 0x80011C84 (84 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"



void pp_hw_voice_activate(u16 index)
{
    AudioState *audio = MX_VOICE(index);
    pp_hw_env_attack(audio);
    audio->active = 1;
}

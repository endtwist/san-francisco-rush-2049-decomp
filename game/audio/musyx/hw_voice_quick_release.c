/*
 * hw_voice_quick_release — MusyX hardware layer: shortens a voice's release
 * time to 20 and, if `release` is set, starts the envelope release at once.
 *
 * ROM: 0x8001489C (92 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_hw_env_release(AudioState *audio);

void pp_hw_voice_quick_release(s32 index, u8 release);

void pp_hw_voice_quick_release(s32 index, u8 release)
{
    AudioState *voice = MX_VOICE(index);
    voice->release_count = 20;
    if (release) {
        pp_hw_env_release(voice);
    }
}

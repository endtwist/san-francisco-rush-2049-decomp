/*
 * hwKeyOff — MusyX hardware layer: key-off for a voice.
 *
 * For an active voice sets the release time to 20. If the voice's key-held
 * flag (offset 1) is set it is cleared and the next envelope update releases
 * the voice; if it is already clear the envelope goes into its release phase
 * at once.
 *
 * ROM: 0x80014B3C (116 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_hw_env_release(AudioState *audio);
void pp_hwKeyOff(s32 index);

void pp_hwKeyOff(s32 index)
{
    AudioState *voice = MX_VOICE(index);
    if (voice->active != 0) {
        voice->release_count = 20;
        if (voice->held != 0) {
            voice->held = 0;
        } else {
            pp_hw_env_release(voice);
        }
    }
}

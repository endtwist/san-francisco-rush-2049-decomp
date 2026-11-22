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

PPRet pp_thunk_hwKeyOff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwKeyOff((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hwKeyOff = { "hwKeyOff", 0x80014B3Cu, "i", 'v', 32, pp_thunk_hwKeyOff, 'g' };

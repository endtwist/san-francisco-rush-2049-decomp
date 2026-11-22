/*
 * hw_voice_quick_release — MusyX hardware layer: shortens a voice's release
 * time to 20 and, if `release` is set, starts the envelope release at once.
 *
 * ROM: 0x8001489C (92 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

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

PPRet pp_thunk_hw_voice_quick_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voice_quick_release((s32)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voice_quick_release = { "hw_voice_quick_release", 0x8001489Cu, "ii", 'v', 32, pp_thunk_hw_voice_quick_release, 'g' };

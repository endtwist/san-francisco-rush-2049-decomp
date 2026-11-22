/*
 * voiceKill — MusyX synth: kills one voice.
 *
 * Detaches it from its public id chain, clears the start flags (bits 0 and
 * 1) and its age counter, and frees it with voiceFree().
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001EB10 (464 bytes)  vidRemoveVoiceReferences
 * ROM: 0x8001F9D0 (72 bytes)  voiceKill
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
#include "musyx_voice.h"
void pp_voiceFree(VoiceState *state);

void pp_voiceKill(VoiceState *state);

void pp_voiceKill(VoiceState *state)
{
    mx_vid_remove_voice_references(state);
    state->flags &= ~3u;
    state->age28 = 0;
    pp_voiceFree(state);
}

PPRet pp_thunk_voiceKill(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceKill((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_voiceKill = { "voiceKill", 0x8001F9D0u, "i", 'v', 32, pp_thunk_voiceKill, 'g' };

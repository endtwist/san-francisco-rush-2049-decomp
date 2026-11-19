/*
 * vidRemoveVoiceReferences — MusyX synth: detaches a voice from its public
 * id chain.
 *
 * Clears the voice's last-started entry, then relinks the chain around it: a
 * voice in the middle just unlinks; the head of a chain with a successor
 * passes the id node to the successor; the only voice of a chain returns its
 * id node to the free list.
 *
 * ROM: 0x8001EB10 (464 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
#include "musyx_voice.h"

void pp_vidRemoveVoiceReferences(VoiceState *state);

void pp_vidRemoveVoiceReferences(VoiceState *state)
{
    mx_vid_remove_voice_references(state);
}

PPRet pp_thunk_vidRemoveVoiceReferences(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vidRemoveVoiceReferences((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_vidRemoveVoiceReferences = { "vidRemoveVoiceReferences", 0x8001EB10u, "i", 'v', 32, pp_thunk_vidRemoveVoiceReferences, 'g' };

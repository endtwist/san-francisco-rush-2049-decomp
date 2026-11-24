/*
 * seqContinue — MusyX sequencer: resumes a paused sequence.
 *
 * Sequence instances are the eight seq_contexts.
 * A running instance gets its play flag set again. If the id has bit 31 set
 * (a crossfade request still waiting for its sync marker) the pause bit of
 * the stored request is cleared instead. Unknown ids are ignored.
 *
 * ROM: 0x80018FEC (128 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_seqContinue(u32 identifier)
{
    u32 index;
    index = mx_seq_private_id(identifier);
    if (index != 0xFFFFFFFFu) {
        MX_CHECK(index & 0x7FFFFFFFu, seq_contexts);
        if ((index & 0x80000000u) == 0) {
            seq_contexts[index].activeFC0 = 1;
        } else {
            seq_contexts[index & 0x7FFFFFFFu].request.flags = (u8)(seq_contexts[index & 0x7FFFFFFFu].request.flags & ~8);
        }
    }
}

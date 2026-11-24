/*
 * seqStop — MusyX sequencer: stops a sequence.
 *
 * Like pp_seqPause(), and also marks the instance's slot free. For a crossfade
 * request still waiting (id with bit 31) the stored request is cancelled.
 *
 * ROM: 0x80018D40 (236 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_seqStop(u32 identifier)
{
    u32 index;
    identifier = mx_seq_private_id(identifier);
    if (identifier != 0xFFFFFFFFu) {
        index = identifier & 0x7FFFFFFFu;
        if ((identifier & 0x80000000u) == 0) {
            if (seq_contexts[index].activeFC0 && !seq_contexts[index].inactiveFC1) {
                seq_contexts[index].activeFC0 = 0;
                pp_seq_notes_kill(&seq_contexts[index]);
                pp_seq_notes_release(&seq_contexts[index]);
            }
            seq_contexts[index].inactiveFC1 = 1;
        } else {
            if (seq_contexts[index].activeFC0 && !seq_contexts[index].inactiveFC1)
                seq_contexts[index].request_result = 0;
        }
    }
}

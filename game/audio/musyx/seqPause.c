/*
 * seqPause — MusyX sequencer: pauses a sequence.
 *
 * Clears the instance's play flag, kills its notes' voices and returns its
 * note lists to the pool. For a crossfade request still waiting (id with bit
 * 31) only the request's pause bit is set.
 *
 * ROM: 0x80018C2C (212 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_seqPause(u32 identifier)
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
        } else {
            if (seq_contexts[index].activeFC0 && !seq_contexts[index].inactiveFC1)
                seq_contexts[index].request.flags = (u8)(seq_contexts[index].request.flags | 8);
        }
    }
}

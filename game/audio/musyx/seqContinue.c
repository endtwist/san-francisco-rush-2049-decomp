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
#include "native/array_bounds.h"


void seqContinue(u32 identifier)
{
    u32 index;
    index = mx_seq_private_id(identifier);
    if (index != 0xFFFFFFFFu) {
        if ((index & (1u << 31)) == 0) {
            seq_contexts[index].playing = 1;
        } else {
            ARRAY_AT(seq_contexts, index & 0x7FFFFFFFu).request.flags = (u8)(ARRAY_AT(seq_contexts, index & 0x7FFFFFFFu).request.flags & ~8);
        }
    }
}

/*
 * seqSpeed — MusyX sequencer: sets a sequence's playback speed (speed,
 * 0x100 is normal).
 *
 * For a crossfade request still waiting (id with bit 31) the value is stored
 * in the request and its speed flag set.
 *
 * ROM: 0x80018F20 (132 bytes)
 */
#include "native/types.h"
#include "musyx.h"

/* the context of the running sequence instance with this public id (bit 31 of the id: the instance is still queued), or -1 */
static s32 seq_find(u32 identifier)
{
    s32 i;
    for (i = 0; i < 8; ++i) {
        if (seq_contexts[i].inactiveFC1 == 0 && seq_contexts[i].identifier == (identifier & 0x7FFFFFFFu)) {
            return i;
        }
    }
    return -1;
}


void pp_seqSpeed(u32 identifier, u16 value)
{
    s32 index = seq_find(identifier);
    if (index >= 0) {
        if ((identifier & 0x80000000u) == 0) {
            seq_contexts[index].speed = value;
        } else {
            seq_contexts[index].request.value = value;
            seq_contexts[index].request.flags = (u8)(seq_contexts[index].request.flags | 32);
        }
    }
}

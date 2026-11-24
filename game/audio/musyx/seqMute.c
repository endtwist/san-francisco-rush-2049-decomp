/*
 * seqMute — MusyX sequencer: sets a sequence's 64-bit track mask.
 *
 * Stores `first` and `second` in the instance's mask words (enabled
 * and second114). For a crossfade request that is still waiting for its sync
 * marker (id with bit 31) they go into the stored request instead and its
 * mute flag is set.
 *
 * ROM: 0x800190AC (152 bytes)
 */
#include "native/types.h"
#include "musyx.h"

/* the context of the running sequence instance with this public id (bit 31 of the id: the instance is still queued), or -1 */
static s32 seq_find(u32 identifier)
{
    s32 i;
    for (i = 0; i < 8; ++i) {
        if (seq_contexts[i].inactiveFC1 == 0 && seq_contexts[i].identifier == (identifier & 2147483647u)) {
            return i;
        }
    }
    return -1;
}


void pp_seqMute(u32 identifier, u32 first, u32 second)
{
    s32 index = seq_find(identifier);
    if (index >= 0) {
        if ((identifier & 2147483648u) == 0) {
            seq_contexts[index].enabled = first;
            seq_contexts[index].second114 = second;
        } else {
            seq_contexts[index].request.first = first;
            seq_contexts[index].request.second = second;
            seq_contexts[index].request.flags = (u8)(seq_contexts[index].request.flags | 16);
        }
    }
}

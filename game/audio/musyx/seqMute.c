/*
 * seqMute — MusyX sequencer: sets a sequence's 64-bit track mask.
 *
 * Stores `first` and `second` in the instance's mask words (offsets 0x110
 * and 0x114). For a crossfade request that is still waiting for its sync
 * marker (id with bit 31) they go into the stored request instead and its
 * mute flag is set.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x800190AC (152 bytes)  seqMute
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"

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

void pp_seqMute(u32 identifier, u32 first, u32 second);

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

PPRet pp_thunk_seqMute(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqMute(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_seqMute = { "seqMute", 0x800190ACu, "iii", 'v', 32, pp_thunk_seqMute, 'g' };

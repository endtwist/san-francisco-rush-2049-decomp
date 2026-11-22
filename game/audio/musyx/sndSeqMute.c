/*
 * sndSeqMute — MusyX API: sets a sequence's track mask (seqMute) under the
 * engine lock, if the engine is running.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x800190AC (152 bytes)  seqMute
 * ROM: 0x80019144 (80 bytes)  sndSeqMute
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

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

static void pp_seqMute(u32 identifier, u32 first, u32 second)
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

void pp_sndSeqMute(u32 identifier, u32 first, u32 second);

void pp_sndSeqMute(u32 identifier, u32 first, u32 second)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_seqMute(identifier, first, second);
        pp_hwEnableIrq();
    }
}

PPRet pp_thunk_sndSeqMute(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndSeqMute(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_sndSeqMute = { "sndSeqMute", 0x80019144u, "iii", 'v', 32, pp_thunk_sndSeqMute, 'g' };

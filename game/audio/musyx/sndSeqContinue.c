/*
 * sndSeqContinue — MusyX API: resumes a sequence (seqContinue) under the
 * engine lock, if the engine is running.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80018FEC (128 bytes)  seqContinue
 * ROM: 0x8001906C (64 bytes)  sndSeqContinue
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

static void pp_seqContinue(u32 identifier)
{
    s32 index = seq_find(identifier);
    if (index >= 0) {
        if ((identifier & 2147483648u) == 0) {
            seq_contexts[index].activeFC0 = 1;
        } else {
            seq_contexts[index].request.flags = (u8)(seq_contexts[index].request.flags & ~8);
        }
    }
}

void pp_sndSeqContinue(u32 identifier);

void pp_sndSeqContinue(u32 identifier)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_seqContinue(identifier);
        pp_hwEnableIrq();
    }
}

PPRet pp_thunk_sndSeqContinue(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndSeqContinue(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sndSeqContinue = { "sndSeqContinue", 0x8001906Cu, "i", 'v', 32, pp_thunk_sndSeqContinue, 'g' };

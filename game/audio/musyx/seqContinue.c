/*
 * seqContinue — MusyX sequencer: resumes a paused sequence.
 *
 * Sequence instances are 0xFF8-byte contexts, eight of them from 0x80043EB8.
 * A running instance gets its play flag set again. If the id has bit 31 set
 * (a crossfade request still waiting for its sync marker) the pause bit of
 * the stored request is cleared instead. Unknown ids are ignored.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80018FEC (128 bytes)  seqContinue
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_seqContinue(u32 identifier);

void pp_seqContinue(u32 identifier)
{
    u32 index;
    index = mx_seq_private_id(identifier);
    if (index != 4294967295u) {
        MX_CHECK(index & 2147483647u, seq_contexts);
        if ((index & 2147483648u) == 0) {
            seq_contexts[index].activeFC0 = 1;
        } else {
            seq_contexts[index & 2147483647u].request.flags = (u8)(seq_contexts[index & 2147483647u].request.flags & ~8);
        }
    }
}

PPRet pp_thunk_seqContinue(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqContinue(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_seqContinue = { "seqContinue", 0x80018FECu, "i", 'v', 32, pp_thunk_seqContinue, 'g' };

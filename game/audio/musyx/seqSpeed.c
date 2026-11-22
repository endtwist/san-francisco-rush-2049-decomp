/*
 * seqSpeed — MusyX sequencer: sets a sequence's playback speed (offset
 * 0xFC2, 0x100 is normal).
 *
 * For a crossfade request still waiting (id with bit 31) the value is stored
 * in the request and its speed flag set.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80018F20 (132 bytes)  seqSpeed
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

void pp_seqSpeed(u32 identifier, u16 value);

void pp_seqSpeed(u32 identifier, u16 value)
{
    s32 index = seq_find(identifier);
    if (index >= 0) {
        if ((identifier & 2147483648u) == 0) {
            seq_contexts[index].speed = value;
        } else {
            seq_contexts[index].request.value = value;
            seq_contexts[index].request.flags = (u8)(seq_contexts[index].request.flags | 32);
        }
    }
}

PPRet pp_thunk_seqSpeed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqSpeed(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_seqSpeed = { "seqSpeed", 0x80018F20u, "ii", 'v', 32, pp_thunk_seqSpeed, 'g' };

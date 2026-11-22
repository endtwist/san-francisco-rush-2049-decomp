/*
 * sndSeqSpeed — MusyX API: sets a sequence's speed (seqSpeed) under the
 * engine lock, if the engine is running.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80018F20 (132 bytes)  seqSpeed
 * ROM: 0x80018FA4 (72 bytes)  sndSeqSpeed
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

static void pp_seqSpeed(u32 identifier, u16 value)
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

void pp_sndSeqSpeed(u32 identifier, u16 value);

void pp_sndSeqSpeed(u32 identifier, u16 value)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_seqSpeed(identifier, value);
        pp_hwEnableIrq();
    }
}

PPRet pp_thunk_sndSeqSpeed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndSeqSpeed(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sndSeqSpeed = { "sndSeqSpeed", 0x80018FA4u, "ii", 'v', 32, pp_thunk_sndSeqSpeed, 'g' };

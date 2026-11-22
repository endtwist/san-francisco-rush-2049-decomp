/*
 * sndSeqVolume — MusyX API: sets or fades a sequence's volume (seqVolume)
 * under the engine lock, if the engine is running.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80019194 (476 bytes)  seqVolume
 * ROM: 0x80019370 (88 bytes)  sndSeqVolume
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);
void pp_synthVolume(u8 volume, u16 time, u8 vGroup, u8 seqMode, u32 seqId);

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

static void pp_seqVolume(u8 channel, u16 duration, u32 identifier, u8 flags)
{
    u32 original = identifier;
    s32 index = seq_find(identifier);
    s32 i;
    if (index >= 0) {
        SequenceContext *ctx = &seq_contexts[index];
        if (!(identifier & 2147483648u)) {
            pp_synthVolume(channel, duration, ctx->channelFC4, flags, original);
            for (i = 0; i < 64; i++) {
                if (ctx->channels528[i] != ctx->channelFC4) {
                    pp_synthVolume(channel, duration, ctx->channels528[i], 0, 0);
                }
            }
        } else {
            switch (flags & 15) {
            case 0:
                ctx->request.channel = channel;
                break;
            case 1:
                ctx->request_result = 0;
                break;
            case 2:
                ctx->request.channel = channel;
                ctx->request.flags = (u8)(ctx->request.flags | 8);
                break;
            case 3:
                ctx->request.channel = channel;
                ctx->request.flags = (u8)(ctx->request.flags | 128);
                break;
            }
        }
    }
}

void pp_sndSeqVolume(u8 value, u16 duration, u32 identifier, u8 mode);

void pp_sndSeqVolume(u8 value, u16 duration, u32 identifier, u8 mode)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_seqVolume(value, duration, identifier, mode);
        pp_hwEnableIrq();
    }
}

PPRet pp_thunk_sndSeqVolume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndSeqVolume((u8)a[0].v.i, (u16)a[1].v.i, a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sndSeqVolume = { "sndSeqVolume", 0x80019370u, "iiii", 'v', 32, pp_thunk_sndSeqVolume, 'g' };

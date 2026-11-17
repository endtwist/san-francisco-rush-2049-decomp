/*
 * seqCrossFade — MusyX sequencer: fades one sequence out and brings another
 * in.
 *
 * `state` is a 40-byte request naming the sequence to fade out, fade
 * durations, the next sequence (or a song group, program and stream to
 * start), a volume, optional mute masks and speed, and flags. If flag 4 is
 * set the request is copied into the old sequence's context to be run at its
 * next sync marker, `result` is set to the old id with bit 31 set, and
 * nothing else happens yet. Otherwise the old sequence is faded to 0 (the
 * fade mode comes from the request flags). Then, when `result` is not null,
 * either the existing next sequence (flag 2) is continued, faded in to the
 * requested volume and given its mute masks and speed, with its id in
 * `*result` (or -1 if it is gone), or a new song is started with
 * seqPlaySong() and `*result` gets the new id (muted at once if flag 128 is
 * set). `unlocked` is non-zero when the caller already holds the engine
 * lock; otherwise the locking sndSeq* entry points are used.
 *
 * ROM: 0x80019490 (960 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_seqCrossFade(u32 state, u32 result, u8 unlocked);

void pp_seqCrossFade(u32 state, u32 result, u8 unlocked)
{
    PP_FRAME(_fp, 32);
    {
        u32 index;
        u32 context;
        index = seqGetPrivateId(pp_ld_u32(state + 0 /*SequenceRequest.identifier*/));
        if (index != 4294967295u)
            {
                if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 4)
                    {
                        context = 0x80043EB8u + index * 4088u * 1u;
                        pp_copy(context + 4040 /*SequenceContext.request*/, state, 40u);
                        pp_st_u8(context + 4040 /*SequenceContext.request*/ + 38 /*SequenceRequest.flags*/, (u8)(pp_ld_u8(context + 4040 /*SequenceContext.request*/ + 38 /*SequenceRequest.flags*/) & ~4));
                        pp_st_u8(context + 4084 /*SequenceContext.pending*/, 1);
                        pp_st_u32(context + 4080 /*SequenceContext.pendingResult*/, result);
                        pp_st_u32(result, pp_ld_u32(state + 0 /*SequenceRequest.identifier*/) | 2147483648u);
                    }
                else
                    {
                        if (unlocked)
                            {
                                if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 1)
                                    seqVolume(0, pp_ld_u16(state + 4 /*SequenceRequest.duration*/), pp_ld_u32(state + 0 /*SequenceRequest.identifier*/), 2);
                                else
                                    if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 64)
                                        seqVolume(0, pp_ld_u16(state + 4 /*SequenceRequest.duration*/), pp_ld_u32(state + 0 /*SequenceRequest.identifier*/), 3);
                                    else
                                        seqVolume(0, pp_ld_u16(state + 4 /*SequenceRequest.duration*/), pp_ld_u32(state + 0 /*SequenceRequest.identifier*/), 1);
                            }
                        else
                            {
                                if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 1)
                                    sndSeqVolume(0, pp_ld_u16(state + 4 /*SequenceRequest.duration*/), pp_ld_u32(state + 0 /*SequenceRequest.identifier*/), 2);
                                else
                                    if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 64)
                                        sndSeqVolume(0, pp_ld_u16(state + 4 /*SequenceRequest.duration*/), pp_ld_u32(state + 0 /*SequenceRequest.identifier*/), 3);
                                    else
                                        sndSeqVolume(0, pp_ld_u16(state + 4 /*SequenceRequest.duration*/), pp_ld_u32(state + 0 /*SequenceRequest.identifier*/), 1);
                            }
                        if (result != 0)
                            {
                                if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 2)
                                    {
                                        if (seqGetPrivateId(pp_ld_u32(state + 8 /*SequenceRequest.nextIdentifier*/)) != 4294967295u)
                                            {
                                                if (unlocked)
                                                    {
                                                        seqContinue(pp_ld_u32(state + 8 /*SequenceRequest.nextIdentifier*/));
                                                        seqVolume(pp_ld_u8(state + 24 /*SequenceRequest.channel*/), pp_ld_u16(state + 12 /*SequenceRequest.nextDuration*/), pp_ld_u32(state + 8 /*SequenceRequest.nextIdentifier*/), 0);
                                                        if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 16)
                                                            seqMute(pp_ld_u32(state + 8 /*SequenceRequest.nextIdentifier*/), pp_ld_u32(state + 28 /*SequenceRequest.first*/), pp_ld_u32(state + 32 /*SequenceRequest.second*/));
                                                        if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 32)
                                                            seqSpeed(pp_ld_u32(state + 8 /*SequenceRequest.nextIdentifier*/), pp_ld_u16(state + 36 /*SequenceRequest.value*/));
                                                    }
                                                else
                                                    {
                                                        sndSeqContinue(pp_ld_u32(state + 8 /*SequenceRequest.nextIdentifier*/));
                                                        sndSeqVolume(pp_ld_u8(state + 24 /*SequenceRequest.channel*/), pp_ld_u16(state + 12 /*SequenceRequest.nextDuration*/), pp_ld_u32(state + 8 /*SequenceRequest.nextIdentifier*/), 0);
                                                        if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 16)
                                                            sndSeqMute(pp_ld_u32(state + 8 /*SequenceRequest.nextIdentifier*/), pp_ld_u32(state + 28 /*SequenceRequest.first*/), pp_ld_u32(state + 32 /*SequenceRequest.second*/));
                                                        if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 32)
                                                            sndSeqSpeed(pp_ld_u32(state + 8 /*SequenceRequest.nextIdentifier*/), pp_ld_u16(state + 36 /*SequenceRequest.value*/));
                                                    }
                                                pp_st_u32(result, pp_ld_u32(state + 8 /*SequenceRequest.nextIdentifier*/));
                                            }
                                        else
                                            pp_st_u32(result, 4294967295u);
                                    }
                                else
                                    {
                                        pp_st_u32(_fp + 0 + 0 /*SequenceOptions.flags*/, 4);
                                        if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 8)
                                            pp_st_u32(_fp + 0 + 0 /*SequenceOptions.flags*/, 20);
                                        if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 32)
                                            {
                                                pp_st_u32(_fp + 0 + 0 /*SequenceOptions.flags*/, pp_ld_u32(_fp + 0 + 0 /*SequenceOptions.flags*/) | 2);
                                                pp_st_u16(_fp + 0 + 12 /*SequenceOptions.value*/, pp_ld_u16(state + 36 /*SequenceRequest.value*/));
                                            }
                                        if (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 16)
                                            {
                                                pp_st_u32(_fp + 0 + 0 /*SequenceOptions.flags*/, pp_ld_u32(_fp + 0 + 0 /*SequenceOptions.flags*/) | 1);
                                                pp_st_u32(_fp + 0 + 4 /*SequenceOptions.first*/, pp_ld_u32(state + 28 /*SequenceRequest.first*/));
                                                pp_st_u32(_fp + 0 + 8 /*SequenceOptions.second*/, pp_ld_u32(state + 32 /*SequenceRequest.second*/));
                                            }
                                        pp_st_u16(_fp + 0 + 14 /*SequenceOptions.duration*/, pp_ld_u16(state + 12 /*SequenceRequest.nextDuration*/));
                                        pp_st_u8(_fp + 0 + 16 /*SequenceOptions.channel*/, pp_ld_u8(state + 24 /*SequenceRequest.channel*/));
                                        pp_st_u8(_fp + 0 + 24 /*SequenceOptions.channelCount*/, 0);
                                        if (unlocked)
                                            {
                                                pp_st_u32(result, seqPlaySong(pp_ld_u16(state + 20 /*SequenceRequest.group*/), pp_ld_u16(state + 22 /*SequenceRequest.program*/), pp_ld_u32(state + 16 /*SequenceRequest.stream*/), _fp + 0, 1));
                                                if (pp_ld_u32(result) != 4294967295u && (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 128))
                                                    seqMute(pp_ld_u32(result), 0, 0);
                                            }
                                        else
                                            {
                                                pp_st_u32(result, sndSeqPlayEx(pp_ld_u16(state + 20 /*SequenceRequest.group*/), pp_ld_u16(state + 22 /*SequenceRequest.program*/), pp_ld_u32(state + 16 /*SequenceRequest.stream*/), _fp + 0));
                                                if (pp_ld_u32(result) != 4294967295u && (pp_ld_u8(state + 38 /*SequenceRequest.flags*/) & 128))
                                                    sndSeqMute(pp_ld_u32(result), 0, 0);
                                            }
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_seqCrossFade(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqCrossFade(a[0].v.i, a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_seqCrossFade = { "seqCrossFade", 0x80019490u, "iii", 'v', 32, pp_thunk_seqCrossFade, 'g' };

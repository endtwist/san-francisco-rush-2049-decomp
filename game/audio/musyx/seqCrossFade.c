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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"
#include "native/nat_seq.h"
#include "native/nat_buf.h"
#include "rom_calls.h"
s32 pp_sndSeqPlayEx(u16 group, u16 item, u32 context, u32 option);
void pp_seqSpeed(u32 identifier, u16 value);
void pp_sndSeqSpeed(u32 identifier, u16 value);
void pp_seqContinue(u32 identifier);
void pp_sndSeqContinue(u32 identifier);
void pp_seqMute(u32 identifier, u32 first, u32 second);
void pp_sndSeqMute(u32 identifier, u32 first, u32 second);
void pp_seqVolume(u8 channel, u16 duration, u32 identifier, u8 flags);
void pp_sndSeqVolume(u8 value, u16 duration, u32 identifier, u8 mode);
u32 pp_seqGetPrivateId(u32 identifier);

void pp_seqCrossFade(const SequenceRequest *state, u32 *result, u8 unlocked);

/* seqCrossFade @ 0x80019490. `state` is the request record (SequenceRequest), `result` the caller's word for the id of the sequence that
 * plays afterwards (a context keeps its address while the request waits for the sync marker). The options of a song started here are a
 * local record that the original kept in its 32-byte frame; the callee call takes its address. */
void pp_seqCrossFade(const SequenceRequest *state, u32 *result, u8 unlocked)
{
    SequenceOptions options;
    u32 options_addr;
    u32 index;
    SequenceContext *context;
    memset(&options, 0, sizeof options);
    index = pp_seqGetPrivateId(state->identifier);
    if (index != 4294967295u) {
        if (state->flags & 4) {
            context = &NAT_AT(seq_contexts, index);
            /* the request is copied into the context's request members (all 40 bytes, pads included) */
            context->request_identifier = state->identifier;
            context->request_duration = state->duration;
            context->request_pad_4046 = state->pad06;
            context->request_next_identifier = state->next_identifier;
            context->request_next_duration = state->next_duration;
            context->request_pad_4054 = state->pad0E;
            context->request_stream = state->stream;
            context->request_group = state->group;
            context->request_program = state->program;
            context->valueFE0 = state->channel;
            context->request_pad_4065[0] = state->pad19[0];
            context->request_pad_4065[1] = state->pad19[1];
            context->request_pad_4065[2] = state->pad19[2];
            context->firstFE4 = state->first;
            context->secondFE8 = state->second;
            context->valueFEC = state->value;
            context->flags = state->flags;
            context->request_pad_4079 = state->pad27;
            context->flags = (u8)(context->flags & ~4);
            context->pending_FF4 = 1;
            context->pendingFF0 = result;
            *result = state->identifier | 2147483648u;
        } else {
            if (unlocked) {
                if (state->flags & 1)
                    pp_seqVolume(0, state->duration, state->identifier, 2);
                else if (state->flags & 64)
                    pp_seqVolume(0, state->duration, state->identifier, 3);
                else
                    pp_seqVolume(0, state->duration, state->identifier, 1);
            } else {
                if (state->flags & 1)
                    pp_sndSeqVolume(0, state->duration, state->identifier, 2);
                else if (state->flags & 64)
                    pp_sndSeqVolume(0, state->duration, state->identifier, 3);
                else
                    pp_sndSeqVolume(0, state->duration, state->identifier, 1);
            }
            if (result != NULL) {
                if (state->flags & 2) {
                    if (pp_seqGetPrivateId(state->next_identifier) != 4294967295u) {
                        if (unlocked) {
                            pp_seqContinue(state->next_identifier);
                            pp_seqVolume(state->channel, state->next_duration, state->next_identifier, 0);
                            if (state->flags & 16)
                                pp_seqMute(state->next_identifier, state->first, state->second);
                            if (state->flags & 32)
                                pp_seqSpeed(state->next_identifier, state->value);
                        } else {
                            pp_sndSeqContinue(state->next_identifier);
                            pp_sndSeqVolume(state->channel, state->next_duration, state->next_identifier, 0);
                            if (state->flags & 16)
                                pp_sndSeqMute(state->next_identifier, state->first, state->second);
                            if (state->flags & 32)
                                pp_sndSeqSpeed(state->next_identifier, state->value);
                        }
                        *result = state->next_identifier;
                    } else {
                        *result = 4294967295u;
                    }
                } else {
                    options.flags = 4;
                    if (state->flags & 8)
                        options.flags = 20;
                    if (state->flags & 32) {
                        options.flags = options.flags | 2;
                        options.speed = state->value;
                    }
                    if (state->flags & 16) {
                        options.flags = options.flags | 1;
                        options.enabled[0] = state->first;
                        options.enabled[1] = state->second;
                    }
                    options.fade_time = state->next_duration;
                    options.volume = state->channel;
                    options.fade_count = 0;
                    options_addr = nat_frame_local(&options, sizeof options, 32, 0);
                    if (unlocked) {
                        *result = (u32)seqPlaySong(state->group, state->program, state->stream, options_addr, 1);
                        if (*result != 4294967295u && (state->flags & 128))
                            pp_seqMute(*result, 0, 0);
                    } else {
                        *result = (u32)pp_sndSeqPlayEx(state->group, state->program, state->stream, options_addr);
                        if (*result != 4294967295u && (state->flags & 128))
                            pp_sndSeqMute(*result, 0, 0);
                    }
                    nat_local_release(&options);
                }
            }
        }
    }
}

PPRet pp_thunk_seqCrossFade(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    /* `result` is a word of the caller's memory: a local copy registered at its address (a context may keep the pointer, and the export maps it
     * back), written back after the call */
    u32 *word = NULL;
    if (a[1].v.i) {
        word = (u32 *)malloc(sizeof *word);
        *word = nt_rd32(a[1].v.i);
        nat_foreign_add(a[1].v.i, 4, word, 4, 0, 0, "result word");
    }
    pp_seqCrossFade(nat_seq_request_view(a[0].v.i), word, (u8)a[2].v.i);
    if (word)
        nt_wr32(a[1].v.i, *word);
    return r;
}
const PPPortInfo pp_info_seqCrossFade = { "seqCrossFade", 0x80019490u, "iii", 'v', 32, pp_thunk_seqCrossFade, 'g' };

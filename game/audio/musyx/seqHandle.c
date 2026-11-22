/*
 * seqHandle — MusyX sequencer: per-tick update of all playing sequences.
 *
 * Does nothing until the engine is configured (0x8004F808 non-zero). For
 * each of the 8 instances with its play flag set it makes that instance
 * current (context pointer 0x8004BE80, index 0x8004BE78, fade-out state
 * 0x8004BE7C) and runs one step: tempo track, tick rate, master time,
 * pattern list, track events, pitch bend and modulation streams, track time
 * and note key-offs, then frees the notes whose voices have ended. An
 * instance whose pattern list, track events and key-offs all report nothing
 * left is marked finished and free.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017470 (96 bytes)  seq_keyoff_note_free
 * ROM: 0x80017540 (104 bytes)  seq_keyoff_notes_reap
 * ROM: 0x80018A30 (188 bytes)  seq_tempo_track_handle
 * ROM: 0x800198C8 (300 bytes)  seqHandle
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
u8 pp_seq_track_events_handle(void);
void pp_seq_track_time_advance(void);
s32 pp_seq_note_keyoffs_handle(void);
void pp_seq_pitchbend_stream_handle(void);
void pp_seq_modwheel_stream_handle(void);
u8 pp_seq_pattern_list_handle(void);
void pp_seq_tick_rate_update(void);
void pp_seq_master_time_advance(void);
void pp_synthSetBpm(u32 value, u8 index);
s32 pp_synthIsFadeOutActive(u8 index);
u32 pp_sndFXCheck(u32 value);

static void pp_seq_keyoff_note_free(SequenceNode *node);
static void pp_seq_keyoff_notes_reap(void);
static void pp_seq_tempo_track_handle(void);
void pp_seqHandle(void);

/* takes a note off the pending list of the current context and puts it on the free list */
static void pp_seq_keyoff_note_free(SequenceNode *node)
{
    if (node->next != NULL) {
        node->next->previous = node->previous;
    }
    if (node->previous != NULL) {
        node->previous->next = node->next;
    } else {
        seq.current_context->note_tail = node->next;
    }
    node->next = seq_80043EB0.note_free_list;
    if (node->next != NULL) {
        seq_80043EB0.note_free_list->previous = node;
    }
    node->previous = NULL;
    seq_80043EB0.note_free_list = node;
}

static void pp_seq_keyoff_notes_reap(void)
{
    SequenceNode *entry;
    SequenceNode *next;
    entry = seq.current_context->note_tail;
    while (entry != NULL) {
        next = entry->next;
        if (pp_sndFXCheck(entry->identifier) == 4294967295u)
            pp_seq_keyoff_note_free(entry);
        entry = next;
    }
}

/* the tempo track: {time, value} pairs of the loaded song, ended by time 0xFFFFFFFF; currentF6C is the address of the next pair */
static void pp_seq_tempo_track_handle(void)
{
    SequenceContext *context = seq.current_context;
    if (context->timingStartF68) {
        while (mxr_be32((const u8 *)context->currentF6C) != 4294967295u) {
            if (context->highF74 + context->half120 < mxr_be32((const u8 *)context->currentF6C))
                break;
            context->rate124 = mxr_be32((const u8 *)context->currentF6C + 4);
            pp_synthSetBpm(context->rate124, (u8)seq.current_index);
            context->currentF6C = (const u8 *)context->currentF6C + 8;
        }
    }
}

void pp_seqHandle(void)
{
    s32 i;
    u8 first;
    u8 second;
    u8 third;
    if (synth.frame_samples) {
        for (i = 0; i < MX_COUNT(seq_contexts); i++) {
            if (seq_contexts[i].activeFC0) {
                seq.current_context = &seq_contexts[i];
                seq.current_index = (u32)i;
                seq.current_fade_out_active = (u8)pp_synthIsFadeOutActive(seq_contexts[i].channelFC4);
                pp_seq_tempo_track_handle();
                pp_seq_tick_rate_update();
                pp_seq_master_time_advance();
                first = (u8)pp_seq_pattern_list_handle();
                second = (u8)pp_seq_track_events_handle();
                pp_seq_pitchbend_stream_handle();
                pp_seq_modwheel_stream_handle();
                pp_seq_track_time_advance();
                third = (u8)pp_seq_note_keyoffs_handle();
                pp_seq_keyoff_notes_reap();
                if (!first && !second && !third) {
                    seq_contexts[i].activeFC0 = 0;
                    seq_contexts[i].inactiveFC1 = 1;
                }
            }
        }
    }
}

PPRet pp_thunk_seqHandle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqHandle();
    return r;
}
const PPPortInfo pp_info_seqHandle = { "seqHandle", 0x800198C8u, "", 'v', 32, pp_thunk_seqHandle, 'g' };

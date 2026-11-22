/*
 * seqKillAllInstances — MusyX sequencer: stops all 8 sequence instances.
 *
 * Each instance's notes are killed, its note lists returned to the pool and
 * its slot marked free.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001729C (176 bytes)  seq_notes_release
 * ROM: 0x8001734C (104 bytes)  seq_notes_kill
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80018D40 (236 bytes)  seqStop
 * ROM: 0x80018E6C (72 bytes)  seqKillAllInstances
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
s32 pp_voiceKillSound(u32 key);

static void pp_seq_notes_release(SequenceContext *state);
static void pp_seq_notes_kill(const SequenceContext *context);
static void pp_seqStop(u32 identifier);
void pp_seqKillAllInstances(void);

/* moves the active and the pending notes of a context to the free list */
static void pp_seq_notes_release(SequenceContext *state)
{
    SequenceNode *node;
    node = state->note_head;
    if (node != NULL) {
        while (node->next != NULL) {
            node = node->next;
        }
        if (seq_80043EB0.note_free_list != NULL) {
            node->next = seq_80043EB0.note_free_list;
            seq_80043EB0.note_free_list->previous = node;
        }
        seq_80043EB0.note_free_list = state->note_head;
        state->note_head = NULL;
    }
    node = state->note_tail;
    if (node != NULL) {
        while (node->next != NULL) {
            node = node->next;
        }
        if (seq_80043EB0.note_free_list != NULL) {
            node->next = seq_80043EB0.note_free_list;
            seq_80043EB0.note_free_list->previous = node;
        }
        seq_80043EB0.note_free_list = state->note_tail;
        state->note_tail = NULL;
    }
}

static void pp_seq_notes_kill(const SequenceContext *context)
{
    const SequenceNode *entry;
    entry = context->note_head;
    while (entry != NULL) {
        pp_voiceKillSound(entry->identifier);
        entry = entry->next;
    }
    entry = context->note_tail;
    while (entry != NULL) {
        pp_voiceKillSound(entry->identifier);
        entry = entry->next;
    }
}

static void pp_seqStop(u32 identifier)
{
    identifier = mx_seq_private_id(identifier);
    if (identifier != 4294967295u) {
        if ((identifier & 2147483648u) == 0) {
            MX_CHECK(identifier, seq_contexts);
            if (seq_contexts[identifier].activeFC0 && !seq_contexts[identifier].inactiveFC1) {
                seq_contexts[identifier].activeFC0 = 0;
                pp_seq_notes_kill(&seq_contexts[identifier]);
                pp_seq_notes_release(&seq_contexts[identifier]);
            }
            seq_contexts[identifier].inactiveFC1 = 1;
        } else {
            identifier = identifier & 2147483647u;
            MX_CHECK(identifier, seq_contexts);
            if (seq_contexts[identifier].activeFC0 && !seq_contexts[identifier].inactiveFC1) {
                seq_contexts[identifier].request_result = 0;
            }
        }
    }
}

void pp_seqKillAllInstances(void)
{
    s32 i;
    for (i = 0; i < MX_COUNT(seq_contexts); i++) {
        pp_seqStop(seq_contexts[i].identifier);
    }
}

PPRet pp_thunk_seqKillAllInstances(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqKillAllInstances();
    return r;
}
const PPPortInfo pp_info_seqKillAllInstances = { "seqKillAllInstances", 0x80018E6Cu, "", 'v', 32, pp_thunk_seqKillAllInstances, 'g' };

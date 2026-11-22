/*
 * seqPause — MusyX sequencer: pauses a sequence.
 *
 * Clears the instance's play flag, kills its notes' voices and returns its
 * note lists to the pool. For a crossfade request still waiting (id with bit
 * 31) only the request's pause bit is set.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001729C (176 bytes)  seq_notes_release
 * ROM: 0x8001734C (104 bytes)  seq_notes_kill
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80018C2C (212 bytes)  seqPause
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
s32 pp_voiceKillSound(u32 key);

static void release_list(SequenceNode **list);
static void pp_seq_notes_release(SequenceContext *state);
static void pp_seq_notes_kill(SequenceContext *context);
void pp_seqPause(u32 identifier);

/* the whole list headed by *list goes in front of the free list */
static void release_list(SequenceNode **list)
{
    SequenceNode *node = *list;
    if (node != NULL) {
        while (node->next != NULL)
            node = node->next;
        if (seq_80043EB0.note_free_list != NULL) {
            node->next = seq_80043EB0.note_free_list;
            seq_80043EB0.note_free_list->previous = node;
        }
        seq_80043EB0.note_free_list = *list;
        *list = NULL;
    }
}

static void pp_seq_notes_release(SequenceContext *state)
{
    release_list(&state->note_head);
    release_list(&state->note_tail);
}

static void pp_seq_notes_kill(SequenceContext *context)
{
    SequenceNode *entry;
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

void pp_seqPause(u32 identifier)
{
    u32 index;
    identifier = mx_seq_private_id(identifier);
    if (identifier != 4294967295u) {
        index = identifier & 2147483647u;
        if ((identifier & 2147483648u) == 0) {
            if (seq_contexts[index].activeFC0 && !seq_contexts[index].inactiveFC1) {
                seq_contexts[index].activeFC0 = 0;
                pp_seq_notes_kill(&seq_contexts[index]);
                pp_seq_notes_release(&seq_contexts[index]);
            }
        } else {
            if (seq_contexts[index].activeFC0 && !seq_contexts[index].inactiveFC1)
                seq_contexts[index].request.flags = (u8)(seq_contexts[index].request.flags | 8);
        }
    }
}

PPRet pp_thunk_seqPause(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqPause(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_seqPause = { "seqPause", 0x80018C2Cu, "i", 'v', 32, pp_thunk_seqPause, 'g' };

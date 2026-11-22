/*
 * seq_keyoff_notes_reap — MusyX sequencer: frees finished key-off notes.
 *
 * Walks the current sequence's key-off list and frees every note whose voice
 * id no longer resolves (pp_sndFXCheck() returns -1).
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017470 (96 bytes)  seq_keyoff_note_free
 * ROM: 0x80017540 (104 bytes)  seq_keyoff_notes_reap
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u32 pp_sndFXCheck(u32 value);

static void pp_seq_keyoff_note_free(SequenceNode *node);
void pp_seq_keyoff_notes_reap(void);

/* takes a note off the key-off list of the current context and puts it on the free list */
static void pp_seq_keyoff_note_free(SequenceNode *node)
{
    if (node->next != NULL)
        node->next->previous = node->previous;
    if (node->previous != NULL)
        node->previous->next = node->next;
    else
        seq.current_context->note_tail = node->next;
    node->next = seq_80043EB0.note_free_list;
    if (node->next != NULL)
        seq_80043EB0.note_free_list->previous = node;
    node->previous = NULL;
    seq_80043EB0.note_free_list = node;
}

void pp_seq_keyoff_notes_reap(void)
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

PPRet pp_thunk_seq_keyoff_notes_reap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_keyoff_notes_reap();
    return r;
}
const PPPortInfo pp_info_seq_keyoff_notes_reap = { "seq_keyoff_notes_reap", 0x80017540u, "", 'v', 32, pp_thunk_seq_keyoff_notes_reap, 'g' };

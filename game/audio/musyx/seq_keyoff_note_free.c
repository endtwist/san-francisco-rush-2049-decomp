/*
 * seq_keyoff_note_free — MusyX sequencer: frees a note from the current
 * sequence's key-off list.
 *
 * Unlinks the note node from the key-off list of the instance at
 * seq.current_context and pushes it on the free note pool
 * (seq_free_notes.note_free_list).
 *
 * ROM: 0x80017470 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_seq_keyoff_note_free(SequenceNode *node);

/* seq_keyoff_note_free: a note of the key-off list goes back to the free list */
void pp_seq_keyoff_note_free(SequenceNode *node)
{
    if (node->next != NULL)
        node->next->previous = node->previous;
    if (node->previous != NULL)
        node->previous->next = node->next;
    else
        seq.current_context->note_tail = node->next;
    node->next = seq_free_notes.note_free_list;
    if (node->next != NULL)
        seq_free_notes.note_free_list->previous = node;
    node->previous = NULL;
    seq_free_notes.note_free_list = node;
}

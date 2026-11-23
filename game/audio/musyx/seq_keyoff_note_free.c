/*
 * seq_keyoff_note_free — MusyX sequencer: frees a note from the current
 * sequence's key-off list.
 *
 * Unlinks the 24-byte note node from the key-off list (context offset 3964
 * of the instance at seq.current_context) and pushes it on the free note pool
 * (0x80043EB0).
 *
 * ROM: 0x80017470 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_seq_keyoff_note_free(SequenceNode *node);

/* seq_keyoff_note_free @ 0x80017470: a note of the key-off list goes back to the free list */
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

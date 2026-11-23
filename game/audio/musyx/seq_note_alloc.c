/*
 * seq_note_alloc — MusyX sequencer: takes a note node from the free pool and
 * pushes it on the current sequence's active note list. Returns the node, or
 * 0 if the pool is empty.
 *
 * ROM: 0x800173B4 (92 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

SequenceNode *pp_seq_note_alloc(void);

/* seq_note_alloc @ 0x800173B4: takes a node off the free list and puts it at the head of the current context's active notes (NULL when none is free) */
SequenceNode *pp_seq_note_alloc(void)
{
    SequenceNode *node = seq_free_notes.note_free_list;
    if (node != NULL) {
        SequenceNode *head;
        seq_free_notes.note_free_list = node->next;
        if (seq_free_notes.note_free_list != NULL)
            seq_free_notes.note_free_list->previous = NULL;
        node->previous = NULL;
        head = seq.current_context->note_head;
        node->next = head;
        if (head != NULL)
            seq.current_context->note_head->previous = node;
        seq.current_context->note_head = node;
    }
    return node;
}

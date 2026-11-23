/*
 * seq_notes_release — MusyX sequencer: returns a sequence instance's active
 * and key-off note lists (note_head and note_tail) to the free note pool.
 *
 * ROM: 0x8001729C (176 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_seq_notes_release(SequenceContext *state);

/* the whole list headed by *list goes in front of the free list */
static void release_list(SequenceNode **list)
{
    SequenceNode *node = *list;
    if (node != NULL) {
        while (node->next != NULL)
            node = node->next;
        if (seq_free_notes.note_free_list != NULL) {
            node->next = seq_free_notes.note_free_list;
            seq_free_notes.note_free_list->previous = node;
        }
        seq_free_notes.note_free_list = *list;
        *list = NULL;
    }
}

/* seq_notes_release: returns the active and the key-off notes of a sequence context to the free list */
void pp_seq_notes_release(SequenceContext *state)
{
    release_list(&state->note_head);
    release_list(&state->note_tail);
}

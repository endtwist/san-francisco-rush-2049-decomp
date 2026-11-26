/*
 * seq_keyoff_notes_reap — MusyX sequencer: frees finished key-off notes.
 *
 * Walks the current sequence's key-off list and frees every note whose voice
 * id no longer resolves (sndFXCheck() returns -1).
 *
 * ROM: 0x80017540 (104 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void seq_keyoff_notes_reap(void)
{
    SequenceNode *entry;
    SequenceNode *next;
    entry = seq.current_context->note_tail;
    while (entry != NULL) {
        next = entry->next;
        if (sndFXCheck(entry->identifier) == 0xFFFFFFFFu)
            seq_keyoff_note_free(entry);
        entry = next;
    }
}

/*
 * seq_notes_kill — MusyX sequencer: kills the voice of every note on a
 * sequence instance's active and key-off lists with voiceKillSound().
 *
 * ROM: 0x8001734C (104 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void seq_notes_kill(SequenceContext *context)
{
    SequenceNode *entry;
    entry = context->note_head;
    while (entry != NULL) {
        voiceKillSound(entry->identifier);
        entry = entry->next;
    }
    entry = context->note_tail;
    while (entry != NULL) {
        voiceKillSound(entry->identifier);
        entry = entry->next;
    }
}

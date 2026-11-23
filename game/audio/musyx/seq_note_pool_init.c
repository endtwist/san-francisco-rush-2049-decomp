/*
 * seq_note_pool_init — MusyX sequencer: links the 256 24-byte note nodes at
 * 0x800426B0 into the free pool (head 0x80043EB0).
 *
 * ROM: 0x800171C0 (220 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_seq_note_pool_init(void);

void pp_seq_note_pool_init(void)
{
    SequenceNode *previous = NULL;
    s32 i;
    seq_free_notes.note_free_list = &seq_nodes[0];
    for (i = 0; i < 256; i++) {
        seq_nodes[i].previous = previous;
        if (previous != NULL) {
            previous->next = &seq_nodes[i];
        }
        previous = &seq_nodes[i];
    }
    previous->next = NULL;
}

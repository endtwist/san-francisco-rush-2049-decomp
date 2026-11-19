/*
 * seq_note_free — MusyX sequencer: unlinks a note from the current
 * sequence's active list and returns it to the free pool.
 *
 * ROM: 0x80017410 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

void pp_seq_note_free(SequenceNode *node);

/* seq_note_free @ 0x80017410: an active note goes back to the free list */
void pp_seq_note_free(SequenceNode *node)
{
    if (node->next != NULL)
        node->next->previous = node->previous;
    if (node->previous != NULL)
        node->previous->next = node->next;
    else
        seq.current_context->note_head = node->next;
    node->next = seq_80043EB0.note_free_list;
    if (node->next != NULL)
        seq_80043EB0.note_free_list->previous = node;
    node->previous = NULL;
    seq_80043EB0.note_free_list = node;
}

PPRet pp_thunk_seq_note_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_seq_note_free((SequenceNode *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_seq_note_free = { "seq_note_free", 0x80017410u, "i", 'v', 32, pp_thunk_seq_note_free, 'g' };

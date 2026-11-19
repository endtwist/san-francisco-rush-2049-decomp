/*
 * seq_note_to_keyoff — MusyX sequencer: moves a note from the current
 * sequence's active list to the head of its key-off list.
 *
 * ROM: 0x800174D0 (112 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

void pp_seq_note_to_keyoff(SequenceNode *node);

/* seq_note_to_keyoff: moves a note from the active list to the head of the key-off list of the current context */
void pp_seq_note_to_keyoff(SequenceNode *node)
{
    SequenceNode *head;
    if (node->next != NULL)
        node->next->previous = node->previous;
    if (node->previous != NULL)
        node->previous->next = node->next;
    else
        seq.current_context->note_head = node->next;
    head = seq.current_context->note_tail;
    node->next = head;
    if (head != NULL)
        seq.current_context->note_tail->previous = node;
    node->previous = NULL;
    seq.current_context->note_tail = node;
}

PPRet pp_thunk_seq_note_to_keyoff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_seq_note_to_keyoff((SequenceNode *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_seq_note_to_keyoff = { "seq_note_to_keyoff", 0x800174D0u, "i", 'v', 32, pp_thunk_seq_note_to_keyoff, 'g' };

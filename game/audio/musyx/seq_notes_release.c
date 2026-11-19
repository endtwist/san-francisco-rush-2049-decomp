/*
 * seq_notes_release — MusyX sequencer: returns a sequence instance's active
 * and key-off note lists (offsets 0xF78 and 0xF7C) to the free note pool.
 *
 * ROM: 0x8001729C (176 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

void pp_seq_notes_release(SequenceContext *state);

/* the whole list headed by *list goes in front of the free list */
static void release_list(SequenceNode **list)
{
    SequenceNode *node = *list;
    if (node != NULL) {
        while (node->next != NULL)
            node = node->next;
        if (seq_80043EB0.note_free_list != NULL) {
            node->next = seq_80043EB0.note_free_list;
            seq_80043EB0.note_free_list->previous = node;
        }
        seq_80043EB0.note_free_list = *list;
        *list = NULL;
    }
}

/* seq_notes_release: returns the active and the key-off notes of a sequence context to the free list */
void pp_seq_notes_release(SequenceContext *state)
{
    release_list(&state->note_head);
    release_list(&state->note_tail);
}

PPRet pp_thunk_seq_notes_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_seq_notes_release((SequenceContext *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_seq_notes_release = { "seq_notes_release", 0x8001729Cu, "i", 'v', 32, pp_thunk_seq_notes_release, 'g' };

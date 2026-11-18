/*
 * seq_keyoff_note_free — MusyX sequencer: frees a note from the current
 * sequence's key-off list.
 *
 * Unlinks the 24-byte note node from the key-off list (context offset 3964
 * of the instance at 0x8004BE80) and pushes it on the free note pool
 * (0x80043EB0).
 *
 * ROM: 0x80017470 (96 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_seq_keyoff_note_free(u32 node);

void pp_seq_keyoff_note_free(u32 node)
{
    {
        if (pp_ld_u32(node + 0 /*SequenceNode.next*/) != 0)
            {
                pp_st_u32(pp_ld_u32(node + 0 /*SequenceNode.next*/) + 4 /*SequenceNode.previous*/, pp_ld_u32(node + 4 /*SequenceNode.previous*/));
            }
        if (pp_ld_u32(node + 4 /*SequenceNode.previous*/) != 0)
            {
                pp_st_u32(pp_ld_u32(node + 4 /*SequenceNode.previous*/) + 0 /*SequenceNode.next*/, pp_ld_u32(node + 0 /*SequenceNode.next*/));
            }
        else
            {
                pp_st_u32(LD(st_seq.current_context) + 3964 /*SequenceContext.pending*/, pp_ld_u32(node + 0 /*SequenceNode.next*/));
            }
        pp_st_u32(node + 0 /*SequenceNode.next*/, LD(st_seq.note_free_list));
        if (pp_ld_u32(node + 0 /*SequenceNode.next*/) != 0)
            {
                pp_st_u32(LD(st_seq.note_free_list) + 4 /*SequenceNode.previous*/, node);
            }
        pp_st_u32(node + 4 /*SequenceNode.previous*/, 0);
        ST(st_seq.note_free_list, node);
    }
}

PPRet pp_thunk_seq_keyoff_note_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_keyoff_note_free(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_seq_keyoff_note_free = { "seq_keyoff_note_free", 0x80017470u, "i", 'v', 32, pp_thunk_seq_keyoff_note_free, 'g' };

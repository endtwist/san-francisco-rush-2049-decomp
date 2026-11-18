/*
 * seq_note_to_keyoff — MusyX sequencer: moves a note from the current
 * sequence's active list to the head of its key-off list.
 *
 * ROM: 0x800174D0 (112 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_seq_note_to_keyoff(u32 node);

void pp_seq_note_to_keyoff(u32 node)
{
    {
        u32 head;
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
                pp_st_u32(LD(st_seq.current_context) + 3960 /*SequenceContext.active*/, pp_ld_u32(node + 0 /*SequenceNode.next*/));
            }
        head = pp_ld_u32(LD(st_seq.current_context) + 3964 /*SequenceContext.pending*/);
        pp_st_u32(node + 0 /*SequenceNode.next*/, head);
        if (head != 0)
            {
                pp_st_u32(pp_ld_u32(LD(st_seq.current_context) + 3964 /*SequenceContext.pending*/) + 4 /*SequenceNode.previous*/, node);
            }
        pp_st_u32(node + 4 /*SequenceNode.previous*/, 0);
        pp_st_u32(LD(st_seq.current_context) + 3964 /*SequenceContext.pending*/, node);
    }
}

PPRet pp_thunk_seq_note_to_keyoff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_note_to_keyoff(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_seq_note_to_keyoff = { "seq_note_to_keyoff", 0x800174D0u, "i", 'v', 32, pp_thunk_seq_note_to_keyoff, 'g' };

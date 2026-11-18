/*
 * seq_note_alloc — MusyX sequencer: takes a note node from the free pool and
 * pushes it on the current sequence's active note list. Returns the node, or
 * 0 if the pool is empty.
 *
 * ROM: 0x800173B4 (92 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_seq_note_alloc(void);

u32 pp_seq_note_alloc(void)
{
    {
        u32 node;
        u32 head;
        node = LD(st_seq.note_free_list);
        if (node != 0)
            {
                ST(st_seq.note_free_list, pp_ld_u32(node + 0 /*SequenceNode.next*/));
                if (LD(st_seq.note_free_list) != 0)
                    {
                        pp_st_u32(LD(st_seq.note_free_list) + 4 /*SequenceNode.previous*/, 0);
                    }
                pp_st_u32(node + 4 /*SequenceNode.previous*/, 0);
                head = pp_ld_u32(LD(st_seq.current_context) + 3960 /*SequenceContext.active*/);
                pp_st_u32(node + 0 /*SequenceNode.next*/, head);
                if (head != 0)
                    {
                        pp_st_u32(pp_ld_u32(LD(st_seq.current_context) + 3960 /*SequenceContext.active*/) + 4 /*SequenceNode.previous*/, node);
                    }
                pp_st_u32(LD(st_seq.current_context) + 3960 /*SequenceContext.active*/, node);
            }
        return node;
    }
}

PPRet pp_thunk_seq_note_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_seq_note_alloc();
    return r;
}
const PPPortInfo pp_info_seq_note_alloc = { "seq_note_alloc", 0x800173B4u, "", 'i', 32, pp_thunk_seq_note_alloc, 'g' };

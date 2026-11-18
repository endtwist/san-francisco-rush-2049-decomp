/*
 * seq_notes_release — MusyX sequencer: returns a sequence instance's active
 * and key-off note lists (offsets 0xF78 and 0xF7C) to the free note pool.
 *
 * ROM: 0x8001729C (176 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_seq_notes_release(u32 state);

void pp_seq_notes_release(u32 state)
{
    {
        u32 node;
        node = pp_ld_u32(state + 3960 /*SequenceContext.active*/);
        if (node != 0)
            {
                while (pp_ld_u32(node + 0 /*SequenceNode.next*/) != 0)
                    {
                        node = pp_ld_u32(node + 0 /*SequenceNode.next*/);
                    }
                if (LD(st_seq.note_free_list) != 0)
                    {
                        pp_st_u32(node + 0 /*SequenceNode.next*/, LD(st_seq.note_free_list));
                        pp_st_u32(LD(st_seq.note_free_list) + 4 /*SequenceNode.previous*/, node);
                    }
                ST(st_seq.note_free_list, pp_ld_u32(state + 3960 /*SequenceContext.active*/));
                pp_st_u32(state + 3960 /*SequenceContext.active*/, 0);
            }
        node = pp_ld_u32(state + 3964 /*SequenceContext.pending*/);
        if (node != 0)
            {
                while (pp_ld_u32(node + 0 /*SequenceNode.next*/) != 0)
                    {
                        node = pp_ld_u32(node + 0 /*SequenceNode.next*/);
                    }
                if (LD(st_seq.note_free_list) != 0)
                    {
                        pp_st_u32(node + 0 /*SequenceNode.next*/, LD(st_seq.note_free_list));
                        pp_st_u32(LD(st_seq.note_free_list) + 4 /*SequenceNode.previous*/, node);
                    }
                ST(st_seq.note_free_list, pp_ld_u32(state + 3964 /*SequenceContext.pending*/));
                pp_st_u32(state + 3964 /*SequenceContext.pending*/, 0);
            }
    }
}

PPRet pp_thunk_seq_notes_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_notes_release(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_seq_notes_release = { "seq_notes_release", 0x8001729Cu, "i", 'v', 32, pp_thunk_seq_notes_release, 'g' };

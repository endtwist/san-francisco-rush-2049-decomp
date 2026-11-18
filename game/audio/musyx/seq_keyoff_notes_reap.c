/*
 * seq_keyoff_notes_reap — MusyX sequencer: frees finished key-off notes.
 *
 * Walks the current sequence's key-off list and frees every note whose voice
 * id no longer resolves (sndFXCheck() returns -1).
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017470 (96 bytes)  seq_keyoff_note_free
 * ROM: 0x80017540 (104 bytes)  seq_keyoff_notes_reap
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_seq_keyoff_note_free(u32 node);
void pp_seq_keyoff_notes_reap(void);

static void pp_seq_keyoff_note_free(u32 node)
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

void pp_seq_keyoff_notes_reap(void)
{
    {
        u32 entry;
        u32 next;
        entry = pp_ld_u32(LD(st_seq.current_context) + 3964 /*SequenceContext.pending*/);
        while (entry != 0)
            {
                next = pp_ld_u32(entry + 0 /*SequenceNode.next*/);
                if (sndFXCheck(pp_ld_u32(entry + 8 /*SequenceNode.identifier*/)) == 4294967295u)
                    pp_seq_keyoff_note_free(entry);
                entry = next;
            }
    }
}

PPRet pp_thunk_seq_keyoff_notes_reap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_keyoff_notes_reap();
    return r;
}
const PPPortInfo pp_info_seq_keyoff_notes_reap = { "seq_keyoff_notes_reap", 0x80017540u, "", 'v', 32, pp_thunk_seq_keyoff_notes_reap, 'g' };

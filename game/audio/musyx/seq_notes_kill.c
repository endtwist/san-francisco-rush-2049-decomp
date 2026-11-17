/*
 * seq_notes_kill — MusyX sequencer: kills the voice of every note on a
 * sequence instance's active and key-off lists with voiceKillSound().
 *
 * ROM: 0x8001734C (104 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_seq_notes_kill(u32 context);

void pp_seq_notes_kill(u32 context)
{
    {
        u32 entry;
        entry = pp_ld_u32(context + 3960 /*SequenceContext.active*/);
        while (entry != 0)
            {
                voiceKillSound(pp_ld_u32(entry + 8 /*SequenceNode.identifier*/));
                entry = pp_ld_u32(entry + 0 /*SequenceNode.next*/);
            }
        entry = pp_ld_u32(context + 3964 /*SequenceContext.pending*/);
        while (entry != 0)
            {
                voiceKillSound(pp_ld_u32(entry + 8 /*SequenceNode.identifier*/));
                entry = pp_ld_u32(entry + 0 /*SequenceNode.next*/);
            }
    }
}

PPRet pp_thunk_seq_notes_kill(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_notes_kill(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_seq_notes_kill = { "seq_notes_kill", 0x8001734Cu, "i", 'v', 32, pp_thunk_seq_notes_kill, 'g' };

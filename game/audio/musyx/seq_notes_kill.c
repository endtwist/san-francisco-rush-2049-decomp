/*
 * seq_notes_kill — MusyX sequencer: kills the voice of every note on a
 * sequence instance's active and key-off lists with pp_voiceKillSound().
 *
 * ROM: 0x8001734C (104 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
s32 pp_voiceKillSound(u32 key);

void pp_seq_notes_kill(SequenceContext *context);

void pp_seq_notes_kill(SequenceContext *context)
{
    SequenceNode *entry;
    entry = context->note_head;
    while (entry != NULL) {
        pp_voiceKillSound(entry->identifier);
        entry = entry->next;
    }
    entry = context->note_tail;
    while (entry != NULL) {
        pp_voiceKillSound(entry->identifier);
        entry = entry->next;
    }
}

PPRet pp_thunk_seq_notes_kill(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_notes_kill((SequenceContext *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_seq_notes_kill = { "seq_notes_kill", 0x8001734Cu, "i", 'v', 32, pp_thunk_seq_notes_kill, 'g' };

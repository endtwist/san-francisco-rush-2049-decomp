/*
 * seqKillAllInstances — MusyX sequencer: stops all 8 sequence instances.
 *
 * Each instance's notes are killed, its note lists returned to the pool and
 * its slot marked free.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001729C (176 bytes)  seq_notes_release
 * ROM: 0x8001734C (104 bytes)  seq_notes_kill
 * ROM: 0x80017644 (220 bytes)  seqGetPrivateId
 * ROM: 0x80018D40 (236 bytes)  seqStop
 * ROM: 0x80018E6C (72 bytes)  seqKillAllInstances
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_seq_notes_release(u32 state);
static void pp_seq_notes_kill(u32 context);
static u32 pp_seqGetPrivateId(u32 identifier);
static void pp_seqStop(u32 identifier);
void pp_seqKillAllInstances(void);

static void pp_seq_notes_release(u32 state)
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

static void pp_seq_notes_kill(u32 context)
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

static u32 pp_seqGetPrivateId(u32 identifier)
{
    {
        s32 i;
        for (i = 0; i < 8; ++i)
            {
                if (LD(arr_80043EB8, i, inactiveFC1) == 0 && LD(arr_80043EB8, i, identifier) == (identifier & 2147483647u))
                    {
                        return (identifier & 2147483648u) | (u32)i;
                    }
            }
        return 4294967295u;
    }
}

static void pp_seqStop(u32 identifier)
{
    {
        identifier = pp_seqGetPrivateId(identifier);
        if (identifier != 4294967295u)
            {
                if ((identifier & 2147483648u) == 0)
                    {
                        if (LD(arr_80043EB8, identifier, activeFC0) && !LD(arr_80043EB8, identifier, inactiveFC1))
                            {
                                ST(arr_80043EB8, identifier, activeFC0, 0);
                                pp_seq_notes_kill(0x80043EB8u + identifier * 4088u);
                                pp_seq_notes_release(0x80043EB8u + identifier * 4088u);
                            }
                        ST(arr_80043EB8, identifier, inactiveFC1, 1);
                    }
                else
                    {
                        identifier = identifier & 2147483647u;
                        if (LD(arr_80043EB8, identifier, activeFC0) && !LD(arr_80043EB8, identifier, inactiveFC1))
                            {
                                ST(arr_80043EB8, identifier, pendingFF0, 0);
                            }
                    }
            }
    }
}

void pp_seqKillAllInstances(void)
{
    {
        s32 i;
        for (i = 0; i < 8; i++)
            {
                pp_seqStop(LD(arr_80043EB8, i, identifier));
            }
    }
}

PPRet pp_thunk_seqKillAllInstances(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqKillAllInstances();
    return r;
}
const PPPortInfo pp_info_seqKillAllInstances = { "seqKillAllInstances", 0x80018E6Cu, "", 'v', 32, pp_thunk_seqKillAllInstances, 'g' };

/*
 * seqHandle — MusyX sequencer: per-tick update of all playing sequences.
 *
 * Does nothing until the engine is configured (0x8004F808 non-zero). For
 * each of the 8 instances with its play flag set it makes that instance
 * current (context pointer 0x8004BE80, index 0x8004BE78, fade-out state
 * 0x8004BE7C) and runs one step: tempo track, tick rate, master time,
 * pattern list, track events, pitch bend and modulation streams, track time
 * and note key-offs, then frees the notes whose voices have ended. An
 * instance whose pattern list, track events and key-offs all report nothing
 * left is marked finished and free.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80017470 (96 bytes)  seq_keyoff_note_free
 * ROM: 0x80017540 (104 bytes)  seq_keyoff_notes_reap
 * ROM: 0x80018A30 (188 bytes)  seq_tempo_track_handle
 * ROM: 0x800198C8 (300 bytes)  seqHandle
 */
#include "pp_rt.h"

static void pp_seq_keyoff_note_free(u32 node);
static void pp_seq_keyoff_notes_reap(void);
static void pp_seq_tempo_track_handle(void);
void pp_seqHandle(void);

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
                pp_st_u32(pp_ld_u32(0x8004BE80u) + 3964 /*SequenceContext.pending*/, pp_ld_u32(node + 0 /*SequenceNode.next*/));
            }
        pp_st_u32(node + 0 /*SequenceNode.next*/, pp_ld_u32(0x80043EB0u));
        if (pp_ld_u32(node + 0 /*SequenceNode.next*/) != 0)
            {
                pp_st_u32(pp_ld_u32(0x80043EB0u) + 4 /*SequenceNode.previous*/, node);
            }
        pp_st_u32(node + 4 /*SequenceNode.previous*/, 0);
        pp_st_u32(0x80043EB0u, node);
    }
}

static void pp_seq_keyoff_notes_reap(void)
{
    {
        u32 entry;
        u32 next;
        entry = pp_ld_u32(pp_ld_u32(0x8004BE80u) + 3964 /*SequenceContext.pending*/);
        while (entry != 0)
            {
                next = pp_ld_u32(entry + 0 /*SequenceNode.next*/);
                if (pp_call_i(0x800201D0u, "i", "sndFXCheck", 1, pp_ai(pp_ld_u32(entry + 8 /*SequenceNode.identifier*/))) == 4294967295u)
                    pp_seq_keyoff_note_free(entry);
                entry = next;
            }
    }
}

static void pp_seq_tempo_track_handle(void)
{
    {
        if (pp_ld_u32(pp_ld_u32(0x8004BE80u) + 3944 /*SequenceContext.timingStartF68*/))
            {
                while (pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 3948 /*SequenceContext.currentF6C*/) + 0 /*SequenceTimedValue.time*/) != 4294967295u)
                    {
                        if (pp_ld_u32(pp_ld_u32(0x8004BE80u) + 3956 /*SequenceContext.highF74*/) + pp_ld_u32(pp_ld_u32(0x8004BE80u) + 288 /*SequenceContext.half120*/) < pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 3948 /*SequenceContext.currentF6C*/) + 0 /*SequenceTimedValue.time*/))
                            break;
                        pp_call_v(0x80019A60u, "ii", "synthSetBpm", 2, pp_ai(pp_st_u32(pp_ld_u32(0x8004BE80u) + 292 /*SequenceContext.rate124*/, pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 3948 /*SequenceContext.currentF6C*/) + 4 /*SequenceTimedValue.value*/))), pp_ai((u8)pp_ld_u32(0x8004BE78u)));
                        ({ u32 _t1 = pp_ld_u32(0x8004BE80u) + 3948 /*SequenceContext.currentF6C*/; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 8; pp_st_u32(_t1, _n); _o; });
                    }
            }
    }
}

void pp_seqHandle(void)
{
    {
        s32 i;
        u8 first;
        u8 second;
        u8 third;
        if (pp_ld_u32(0x8004F808u))
            {
                for (i = 0; i < 8; i++)
                    {
                        if (pp_ld_u8(0x80043EB8u + (u32)i * 4088u + 4032 /*SequenceContext.activeFC0*/))
                            {
                                pp_st_u32(0x8004BE80u, 0x80043EB8u + (u32)i * 4088u);
                                pp_st_u32(0x8004BE78u, (u32)i);
                                pp_st_u8(0x8004BE7Cu, (u8)(s32)pp_call_i(0x8001BDB8u, "i", "synthIsFadeOutActive", 1, pp_ai(pp_ld_u8(0x80043EB8u + (u32)i * 4088u + 4036 /*SequenceContext.channelFC4*/))));
                                pp_seq_tempo_track_handle();
                                pp_call_v(0x8001897Cu, "", "seq_tick_rate_update", 0);
                                pp_call_v(0x80018AECu, "", "seq_master_time_advance", 0);
                                first = (u8)pp_call_i(0x80018634u, "", "seq_pattern_list_handle", 0);
                                second = (u8)pp_call_i(0x80017D38u, "", "seq_track_events_handle", 0);
                                pp_call_v(0x8001824Cu, "", "seq_pitchbend_stream_handle", 0);
                                pp_call_v(0x80018448u, "", "seq_modwheel_stream_handle", 0);
                                pp_call_v(0x800180A0u, "", "seq_track_time_advance", 0);
                                third = (u8)(s32)pp_call_i(0x80018184u, "", "seq_note_keyoffs_handle", 0);
                                pp_seq_keyoff_notes_reap();
                                if (!first && !second && !third)
                                    {
                                        pp_st_u8(0x80043EB8u + (u32)i * 4088u + 4032 /*SequenceContext.activeFC0*/, 0);
                                        pp_st_u8(0x80043EB8u + (u32)i * 4088u + 4033 /*SequenceContext.inactiveFC1*/, 1);
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_seqHandle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seqHandle();
    return r;
}
const PPPortInfo pp_info_seqHandle = { "seqHandle", 0x800198C8u, "", 'v', 32, pp_thunk_seqHandle, 'g' };

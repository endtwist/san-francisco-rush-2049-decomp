/*
 * seq_tempo_track_restart — MusyX sequencer: rewinds the master tempo track.
 *
 * Sets its current entry back to the start and its time to `value`, applies
 * the entries that are already due and recomputes the tick step. Does
 * nothing if there is no master track.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80018A30 (188 bytes)  seq_tempo_track_handle
 * ROM: 0x80018B3C (80 bytes)  seq_tempo_track_restart
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_seq_tempo_track_handle(void);
void pp_seq_tempo_track_restart(u32 value);

static void pp_seq_tempo_track_handle(void)
{
    {
        if (pp_ld_u32(LD(st_seq.current_context) + 3944 /*SequenceContext.timingStartF68*/))
            {
                while (pp_ld_u32(pp_ld_u32(LD(st_seq.current_context) + 3948 /*SequenceContext.currentF6C*/) + 0 /*SequenceTimedValue.time*/) != 4294967295u)
                    {
                        if (pp_ld_u32(LD(st_seq.current_context) + 3956 /*SequenceContext.highF74*/) + pp_ld_u32(LD(st_seq.current_context) + 288 /*SequenceContext.half120*/) < pp_ld_u32(pp_ld_u32(LD(st_seq.current_context) + 3948 /*SequenceContext.currentF6C*/) + 0 /*SequenceTimedValue.time*/))
                            break;
                        synthSetBpm(pp_st_u32(LD(st_seq.current_context) + 292 /*SequenceContext.rate124*/, pp_ld_u32(pp_ld_u32(LD(st_seq.current_context) + 3948 /*SequenceContext.currentF6C*/) + 4 /*SequenceTimedValue.value*/)), (u8)LD(st_seq.current_index));
                        ({ u32 _t1 = LD(st_seq.current_context) + 3948 /*SequenceContext.currentF6C*/; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 8; pp_st_u32(_t1, _n); _o; });
                    }
            }
    }
}

void pp_seq_tempo_track_restart(u32 value)
{
    {
        if (pp_ld_u32(LD(st_seq.current_context) + 3944 /*SequenceContext.timingStartF68*/))
            {
                pp_st_u32(LD(st_seq.current_context) + 3948 /*SequenceContext.currentF6C*/, pp_ld_u32(LD(st_seq.current_context) + 3944 /*SequenceContext.timingStartF68*/));
                pp_st_u32(LD(st_seq.current_context) + 3956 /*SequenceContext.highF74*/, value);
                pp_st_u32(LD(st_seq.current_context) + 3952 /*SequenceContext.lowF70*/, 0);
                pp_seq_tempo_track_handle();
                seq_tick_rate_update();
            }
    }
}

PPRet pp_thunk_seq_tempo_track_restart(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_tempo_track_restart(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_seq_tempo_track_restart = { "seq_tempo_track_restart", 0x80018B3Cu, "i", 'v', 32, pp_thunk_seq_tempo_track_restart, 'g' };

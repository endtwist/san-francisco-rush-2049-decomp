/*
 * seq_tempo_track_handle — MusyX sequencer: applies the tempo changes of the
 * master track that are due.
 *
 * Each 8-byte entry is a time and a tempo; while the next entry's time has
 * been reached, synthSetBpm() is called with its tempo and it becomes the
 * current rate.
 *
 * ROM: 0x80018A30 (188 bytes)
 */
#include "pp_rt.h"

void pp_seq_tempo_track_handle(void);

void pp_seq_tempo_track_handle(void)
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

PPRet pp_thunk_seq_tempo_track_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_tempo_track_handle();
    return r;
}
const PPPortInfo pp_info_seq_tempo_track_handle = { "seq_tempo_track_handle", 0x80018A30u, "", 'v', 32, pp_thunk_seq_tempo_track_handle, 'g' };

/*
 * seq_master_time_advance — MusyX sequencer: advances the master (tempo)
 * track's time by the current tick step.
 *
 * Does nothing if the sequence has no master track. The time is a 16.16
 * value kept as separate fraction and whole parts; the step comes from
 * seq_tick_rate_update().
 *
 * ROM: 0x80018AEC (80 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_seq_master_time_advance(void);

void pp_seq_master_time_advance(void)
{
    {
        u32 value;
        if (pp_ld_u32(LD(st_seq.current_context) + 986 * 4u))
            {
                value = pp_ld_u32(LD(st_seq.current_context) + 70 * 4u) + pp_ld_u32(LD(st_seq.current_context) + 988 * 4u);
                pp_st_u32(LD(st_seq.current_context) + 988 * 4u, value & 65535);
                value = value >> 16;
                pp_st_u32(LD(st_seq.current_context) + 989 * 4u, pp_ld_u32(LD(st_seq.current_context) + 989 * 4u) + value + pp_ld_u32(LD(st_seq.current_context) + 71 * 4u));
            }
    }
}

PPRet pp_thunk_seq_master_time_advance(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_master_time_advance();
    return r;
}
const PPPortInfo pp_info_seq_master_time_advance = { "seq_master_time_advance", 0x80018AECu, "", 'v', 32, pp_thunk_seq_master_time_advance, 'g' };

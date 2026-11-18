/*
 * seq_id_counter_reset — MusyX sequencer: zeroes the public sequence id
 * counter (0x8004BE84).
 *
 * ROM: 0x800175A8 (12 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_seq_id_counter_reset(void);

void pp_seq_id_counter_reset(void)
{
    {
        ST(st_seq.public_id_counter, 0);
    }
}

PPRet pp_thunk_seq_id_counter_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_id_counter_reset();
    return r;
}
const PPPortInfo pp_info_seq_id_counter_reset = { "seq_id_counter_reset", 0x800175A8u, "", 'v', 32, pp_thunk_seq_id_counter_reset, 'g' };

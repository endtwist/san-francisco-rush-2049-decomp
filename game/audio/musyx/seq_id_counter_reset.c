/*
 * seq_id_counter_reset — MusyX sequencer: zeroes the public sequence id
 * counter (0x8004BE84).
 *
 * ROM: 0x800175A8 (12 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_seq_id_counter_reset(void);

void pp_seq_id_counter_reset(void)
{
    seq.public_id_counter = 0;
}

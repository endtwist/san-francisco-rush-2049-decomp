/*
 * seq_master_time_advance — MusyX sequencer: advances the master (tempo)
 * track's time by the current tick step.
 *
 * Does nothing if the sequence has no master track. The time is a 16.16
 * value kept as separate fraction and whole parts; the step comes from
 * pp_seq_tick_rate_update().
 *
 * ROM: 0x80018AEC (80 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void pp_seq_master_time_advance(void)
{
    SequenceContext *ctx = seq.current_context;
    u32 value;
    if (ctx->tempo_track) {
        value = ctx->tick_fraction + ctx->master_time_fraction;
        ctx->master_time_fraction = value & 0xFFFF;
        value = value >> 16;
        ctx->master_time = ctx->master_time + value + (u32)ctx->tick_whole;
    }
}

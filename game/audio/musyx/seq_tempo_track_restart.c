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
#include "native/types.h"
#include "musyx_native.h"
void pp_seq_tick_rate_update(void);
void pp_synthSetBpm(u32 value, u8 index);

void pp_seq_tempo_track_restart(u32 value);

/* the tempo track: {time, value} pairs of big-endian words, the last pair's time 0xFFFFFFFF */
static void seq_tempo_track_handle(void)
{
    SequenceContext *ctx = seq.current_context;
    if (ctx->timingStartF68) {
        while (mxr_be32((const u8 *)ctx->currentF6C) != 4294967295u) {
            if (ctx->highF74 + ctx->half120 < mxr_be32((const u8 *)ctx->currentF6C)) {
                break;
            }
            ctx->rate124 = mxr_be32((const u8 *)ctx->currentF6C + 4);
            pp_synthSetBpm(ctx->rate124, seq.current_index_byte);
            ctx->currentF6C = (const u8 *)ctx->currentF6C + 8;
        }
    }
}

void pp_seq_tempo_track_restart(u32 value)
{
    SequenceContext *ctx = seq.current_context;
    if (ctx->timingStartF68) {
        ctx->currentF6C = ctx->timingStartF68;
        ctx->highF74 = value;
        ctx->lowF70 = 0;
        seq_tempo_track_handle();
        pp_seq_tick_rate_update();
    }
}

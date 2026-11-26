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
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


/* the tempo track: {time, value} pairs of big-endian words, the last pair's time 0xFFFFFFFF */
static void seq_tempo_track_handle(void)
{
    SequenceContext *ctx = seq.current_context;
    if (ctx->tempo_track) {
        while (mxr_be32((const u8 *)ctx->tempo_track_cursor) != 0xFFFFFFFFu) {
            if (ctx->master_time + ctx->tick_half < mxr_be32((const u8 *)ctx->tempo_track_cursor)) {
                break;
            }
            ctx->bpm = mxr_be32((const u8 *)ctx->tempo_track_cursor + 4);
            pp_synthSetBpm(ctx->bpm, seq.current_index_byte);
            ctx->tempo_track_cursor = (u8 *)ctx->tempo_track_cursor + 8;
        }
    }
}

void pp_seq_tempo_track_restart(u32 value)
{
    SequenceContext *ctx = seq.current_context;
    if (ctx->tempo_track) {
        ctx->tempo_track_cursor = ctx->tempo_track;
        ctx->master_time = value;
        ctx->master_time_fraction = 0;
        seq_tempo_track_handle();
        pp_seq_tick_rate_update();
    }
}

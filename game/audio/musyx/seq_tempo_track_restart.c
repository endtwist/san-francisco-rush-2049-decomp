/*
 * seq_tempo_track_restart — MusyX sequencer: rewinds the master tempo track.
 *
 * Sets its current entry back to the start and its time to `value`, applies
 * the entries that are already due (seq_tempo_track_handle) and recomputes the tick step. Does
 * nothing if there is no master track.
 *
 * ROM: 0x80018B3C (80 bytes)  seq_tempo_track_restart
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void seq_tempo_track_restart(u32 value)
{
    SequenceContext *ctx = seq.current_context;
    if (ctx->tempo_track) {
        ctx->tempo_track_cursor = ctx->tempo_track;
        ctx->master_time = value;
        ctx->master_time_fraction = 0;
        seq_tempo_track_handle();
        seq_tick_rate_update();
    }
}

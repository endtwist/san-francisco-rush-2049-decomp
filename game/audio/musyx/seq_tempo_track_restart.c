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
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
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

PPRet pp_thunk_seq_tempo_track_restart(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    mxr_fix(&seq.current_context->timingStartF68);
    mxr_fix(&seq.current_context->currentF6C);
    pp_seq_tempo_track_restart(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_seq_tempo_track_restart = { "seq_tempo_track_restart", 0x80018B3Cu, "i", 'v', 32, pp_thunk_seq_tempo_track_restart, 'g' };

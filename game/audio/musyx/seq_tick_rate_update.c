/*
 * seq_tick_rate_update — MusyX sequencer: recomputes the current sequence's
 * per-tick time step.
 *
 * From the tempo, the mixer's subframe length and output rate and the
 * sequence's speed (0x100 is normal) it works out a 16.16 step, stored as a
 * fraction part (tick_fraction), a whole part (tick_whole) and half the whole
 * part (tick_half).
 *
 * ROM: 0x8001897C (180 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void pp_seq_tick_rate_update(void)
{
    SequenceContext *ctx = seq.current_context;
    u32 value;
    value = (pp_div_u32(ctx->bpm * 3072u, 60u) * (u32)pp_div_s32((s32)((u32)synth.frame_samples << 16), synth.mixer_rate)) >> 3;
    value = (ctx->speed * value) >> 8;
    ctx->tick_fraction = value & 0xFFFF;
    ctx->tick_whole = (s32)(value >> 16);
    ctx->tick_half = (u32)(ctx->tick_whole >> 1);
}

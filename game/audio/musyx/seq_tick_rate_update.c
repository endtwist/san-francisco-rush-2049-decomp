/*
 * seq_tick_rate_update — MusyX sequencer: recomputes the current sequence's
 * per-tick time step.
 *
 * From the tempo, the mixer's subframe length and output rate and the
 * sequence's speed (0x100 is normal) it works out a 16.16 step, stored as a
 * fraction part (fraction118), a whole part (whole11C) and half the whole
 * part (half120).
 *
 * ROM: 0x8001897C (180 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_seq_tick_rate_update(void);

void pp_seq_tick_rate_update(void)
{
    SequenceContext *ctx = seq.current_context;
    u32 value;
    value = (pp_div_u32(ctx->rate124 * 3072u, 60u) * (u32)pp_div_s32((s32)((u32)synth.frame_samples << 16), synth.mixer_rate)) >> 3;
    value = (ctx->speed * value) >> 8;
    ctx->fraction118 = value & 65535;
    ctx->whole11C = (s32)(value >> 16);
    ctx->half120 = (u32)(ctx->whole11C >> 1);
}

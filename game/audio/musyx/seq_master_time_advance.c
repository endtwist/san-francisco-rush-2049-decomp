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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_seq_tick_rate_update(void);

void pp_seq_master_time_advance(void);

void pp_seq_master_time_advance(void)
{
    SequenceContext *ctx = seq.current_context;
    u32 value;
    if (ctx->timingStartF68) {
        value = ctx->fraction118 + ctx->lowF70;
        ctx->lowF70 = value & 65535;
        value = value >> 16;
        ctx->highF74 = ctx->highF74 + value + (u32)ctx->whole11C;
    }
}

PPRet pp_thunk_seq_master_time_advance(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_master_time_advance();
    return r;
}
const PPPortInfo pp_info_seq_master_time_advance = { "seq_master_time_advance", 0x80018AECu, "", 'v', 32, pp_thunk_seq_master_time_advance, 'g' };

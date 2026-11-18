/*
 * seq_tick_rate_update — MusyX sequencer: recomputes the current sequence's
 * per-tick time step.
 *
 * From the tempo, the mixer's subframe length and output rate and the
 * sequence's speed (0x100 is normal) it works out a 16.16 step, stored as a
 * fraction part (offset 0x118), a whole part (0x11C) and half the whole part
 * (0x120).
 *
 * ROM: 0x8001897C (180 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_seq_tick_rate_update(void);

void pp_seq_tick_rate_update(void)
{
    {
        u32 value;
        value = (pp_div_u32(pp_ld_u32(LD(st_seq.current_context) + 292 /*Context.rate124*/) * 3072u, 60u) * (u32)pp_div_s32((s32)((u32)LD(g_synth.frame_samples) << 16), LD(g_synth.mixer_rate))) >> 3;
        value = (pp_ld_u16(LD(st_seq.current_context) + 4034 /*Context.scaleFC2*/) * value) >> 8;
        pp_st_u32(LD(st_seq.current_context) + 280 /*Context.fraction118*/, value & 65535);
        pp_st_s32(LD(st_seq.current_context) + 284 /*Context.whole11C*/, (s32)(value >> 16));
        pp_st_s32(LD(st_seq.current_context) + 288 /*Context.half120*/, pp_ld_s32(LD(st_seq.current_context) + 284 /*Context.whole11C*/) >> 1);
    }
}

PPRet pp_thunk_seq_tick_rate_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_tick_rate_update();
    return r;
}
const PPPortInfo pp_info_seq_tick_rate_update = { "seq_tick_rate_update", 0x8001897Cu, "", 'v', 32, pp_thunk_seq_tick_rate_update, 'g' };

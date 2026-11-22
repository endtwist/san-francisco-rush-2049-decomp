/*
 * synth_mcmd_setup_lfo — SoundMacro command 0x50 (SETUP_LFO): sets the
 * period of LFO `n` (12-byte records from offset 0x168 of the voice) from a
 * time in milliseconds, and restarts its phase if it was already running.
 *
 * ROM: 0x80022C58 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "../nat_frame.h"
#include "rom_calls.h"
void pp_sndConvertMs(u32 time);

u8 pp_synth_mcmd_setup_lfo(VoiceState *state, MacroCommand *command);

/* synth_mcmd_setup_lfo @ 0x80022C58: sets the period (in ms, converted to 24.8 by sndConvertMs) of LFO `index` (0 or 1) of the voice; a running LFO restarts at phase 0 */
u8 pp_synth_mcmd_setup_lfo(VoiceState *state, MacroCommand *command)
{
    u8 index;
    u32 *slot = NAT_FRAME_SLOT(8, 0);
    u32 period;
    index = (u8)(command->word0 >> 8);
    *slot = (u16)(command->word0 >> 16);
    pp_sndConvertMs(nat_map_n64(slot));
    period = *slot;
    if (index == 0) {
        if (state->lfo_vj_period_16C != 0)
            state->lfo_vj_phase = 0;
        state->lfo_vj_period_16C = period;
    } else {
        NAT_IDX(index, 2);
        if (state->lfo_1_period != 0)
            state->lfo_1_phase = 0;
        state->lfo_1_period = period;
    }
    return 0;
}

PPRet pp_thunk_synth_mcmd_setup_lfo(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_setup_lfo((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_setup_lfo = { "synth_mcmd_setup_lfo", 0x80022C58u, "ii", 'i', 8, pp_thunk_synth_mcmd_setup_lfo, 'g' };

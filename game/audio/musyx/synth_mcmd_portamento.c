/*
 * synth_mcmd_portamento — SoundMacro command 0x1B (PORTAMENTO): switches
 * note gliding on or off.
 *
 * Stores the mode (offset 0x98) and the glide time (offset 0x90, in
 * milliseconds or sequencer ticks depending on a command flag). Sub-command
 * 0 turns it off and clears the channel's portamento flag; sub-command 1
 * turns it on, first initialising the glide with synthInitPortamento() if it
 * was off.
 *
 * ROM: 0x800239A4 (304 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "../nat_frame.h"
#include "rom_calls.h"
void pp_synthInitPortamento(VoiceState *state);
void pp_sndConvertTicks(u32 *value, VoiceState *state);
void pp_synth_porta_flag_set(u8 channel, u8 set, u8 value);
void pp_sndConvertMs(u32 time);

u8 pp_synth_mcmd_portamento(VoiceState *state, MacroCommand *command);

/* synth_mcmd_portamento @ 0x800239A4: mode, glide time (ms or ticks, converted in place by the callee), then switches portamento off (0) or on (1) */
u8 pp_synth_mcmd_portamento(VoiceState *state, MacroCommand *command)
{
    u32 *slot = NAT_FRAME_SLOT(8, 0);
    state->state98 = (u8)(command->word0 >> 16);
    *slot = (u16)(command->word1 >> 16);
    if ((u8)(command->word1 >> 8) & 1)
        pp_sndConvertMs(nat_map_n64(slot));
    else
        pp_sndConvertTicks(slot, state);
    state->stored90 = *slot;
    switch ((s32)(u8)(command->word0 >> 8)) {
    case 0:
        state->flags &= (u32)~2048;
        state->flags |= 4096;
        if (state->channel != 255)
            pp_synth_porta_flag_set(state->channel, state->set, 0);
        break;
    case 1:
        if (!(state->flags & 2048))
            pp_synthInitPortamento(state);
        state->flags |= 6144;
        break;
    }
    return 0;
}

PPRet pp_thunk_synth_mcmd_portamento(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_portamento((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_portamento = { "synth_mcmd_portamento", 0x800239A4u, "ii", 'i', 8, pp_thunk_synth_mcmd_portamento, 'g' };

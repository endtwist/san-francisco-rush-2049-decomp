/*
 * synth_mcmd_vibrato — SoundMacro command 0x1C (VIBRATO): sets up the
 * voice's vibrato.
 *
 * Flag 0x8000 (scale by the modulation wheel) is set from the command, and
 * the period (in milliseconds or ticks) is stored at offset 0x70; a period
 * of 0 clears flag 0x4000 and switches vibrato off, otherwise it sets it.
 * The key and cent ranges from the command are normalised into offsets 0x78
 * and 0x79 and the starting phase (offset 0x6C) is 0 or half a period
 * depending on their signs.
 *
 * ROM: 0x80022A98 (448 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "../nat_frame.h"
#include "rom_calls.h"
void pp_sndConvertTicks(u32 *value, VoiceState *state);
void pp_sndConvertMs(u32 time);

u8 pp_synth_mcmd_vibrato(VoiceState *state, cmd_t *command);

/* The period is converted in place by the callee (sndConvertMs / sndConvertTicks, not converted yet): it goes through the frame
 * slot of the unconverted port (8 bytes, slot 0). */
u8 pp_synth_mcmd_vibrato(VoiceState *state, cmd_t *command)
{
    s8 keyRange;
    s8 centRange;
    u32 period;
    u32 *slot;
    if ((u8)(command->unk_0 >> 24) & 3)
        state->flags |= 32768;
    else
        state->flags &= (u32)~32768;
    period = (u16)(command->unk_4 >> 16);
    slot = NAT_FRAME_SLOT(8, 0);
    *slot = period;
    if ((u8)(command->unk_4 >> 8) & 1)
        pp_sndConvertMs(nat_map_n64(slot));
    else
        pp_sndConvertTicks(slot, state);
    period = *slot;
    if (period) {
        state->flags |= 16384;
        state->vibrato_period = period;
        keyRange = (s8)(command->unk_0 >> 8);
        centRange = (s8)(command->unk_0 >> 16);
        if (keyRange < 0) {
            if (centRange < 0)
                state->vibrato_depth_cents = (u8)-centRange;
            else
                state->vibrato_depth_cents = (u8)centRange;
            state->vibrato_depth_keys = (u8)-keyRange;
            state->vibrato_phase = pp_div_u32(state->vibrato_period, 2);
        } else {
            if (centRange < 0) {
                if (keyRange == 0) {
                    state->vibrato_depth_cents = (u8)-centRange;
                    state->vibrato_phase = pp_div_u32(state->vibrato_period, 2);
                } else {
                    --keyRange;
                    state->vibrato_depth_cents = (u8)(100 - centRange);
                    state->vibrato_phase = 0;
                }
            } else {
                state->vibrato_depth_cents = (u8)centRange;
                state->vibrato_phase = 0;
            }
            state->vibrato_depth_keys = (u8)keyRange;
        }
    } else {
        state->flags &= (u32)~16384;
    }
    return 0;
}

PPRet pp_thunk_synth_mcmd_vibrato(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_vibrato((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_vibrato = { "synth_mcmd_vibrato", 0x80022A98u, "ii", 'i', 8, pp_thunk_synth_mcmd_vibrato, 'g' };

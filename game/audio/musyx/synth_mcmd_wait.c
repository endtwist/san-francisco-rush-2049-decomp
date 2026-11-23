/*
 * synth_mcmd_wait — SoundMacro command 0x04 (WAIT): delays the voice.
 *
 * The time is in ticks or, if the command says so, milliseconds; an option
 * picks a random wait below it, and 0xFFFF waits forever. Options can end
 * the wait early: on key-off (returns at once if the voice is already keyed
 * off, otherwise sets flag 4) or when the sample has ended (returns at once
 * if the hardware voice is idle, otherwise sets flag 0x100000). Sets the
 * voice's deadline (offset 0x9C) from its clock (offset 0xA4) or its tick
 * base (offset 0xA0); a deadline that has already passed is not waited for.
 * Returns 1 if the voice must now wait, which ends its time slice.
 *
 * ROM: 0x8002193C (608 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u16 pp_sndRand(void);
void pp_sndConvertTicks(u32 *value, VoiceState *state);
void pp_sndConvertMs(u32 *time);
u8 pp_hwIsActive(s32 index);

u8 pp_synth_mcmd_wait(VoiceState *state, MacroCommand *command);

/* The wait time (milliseconds or ticks) is converted in place by sndConvertMs / sndConvertTicks. */
u8 pp_synth_mcmd_wait(VoiceState *state, MacroCommand *command)
{
    u8 milliseconds;
    u8 result;
    u32 time;
    result = 0;
    time = (u16)(command->word1 >> 16);
    if (time != 0) {
        if ((u8)(command->word0 >> 8) & 1) {
            if (state->flags & 8)
                return 0;
            state->flags |= 4;
        } else {
            state->flags &= ~4u;
        }
        if ((u8)(command->word0 >> 24) & 1) {
            if (!(state->flags & 32) && !(u8)pp_hwIsActive(state->identifier & 255))
                return 0;
            state->flags |= 1048576;
        } else {
            state->flags &= ~1048576u;
        }
        if ((u8)(command->word0 >> 16) & 1)
            time = pp_rem_u32((u16)pp_sndRand(), time);
        if (time != 65535) {
            milliseconds = (u8)((u8)(command->word1 >> 8) & 1);
            if (milliseconds)
                pp_sndConvertMs(&time);
            else
                pp_sndConvertTicks(&time, state);
            if (milliseconds) {
                state->deadline9C = state->wait_clock + time;
            } else {
                state->deadline9C = state->wait_base + time;
                if (state->deadline9C <= state->wait_clock) {
                    state->wait_base = state->deadline9C;
                    state->deadline9C = 0;
                }
            }
        } else {
            state->deadline9C = 4294967295u;
        }
        result = (u8)(state->deadline9C != 0);
    }
    return result;
}

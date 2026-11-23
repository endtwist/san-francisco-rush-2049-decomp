/*
 * synth_volume_ramp_start — MusyX synth: starts a voice volume ramp for the
 * ENVELOPE and FADE_IN commands.
 *
 * The duration (command time in ticks or milliseconds) goes to volume_ramp_time.
 * The target is scale * volume / 128 plus an offset, limited to 0x7F0000 and
 * passed through the command's curve; the per-millisecond step (volume_delta)
 * is (target - start) / milliseconds. The voice volume is set to `start` and
 * flag 0x20000 marks the ramp as running.
 *
 * ROM: 0x800233B0 (368 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_sndConvertTicks(u32 *value, VoiceState *state);
u32 pp_sndConvert2Ms(u32 time);
u32 pp_synth_volume_curve(u32 volume, u16 curve);
void pp_sndConvertMs(u32 *time);

u8 pp_synth_volume_ramp_start(VoiceState *state, MacroCommand *command, u32 start);

/* Starts a ramp of the voice volume from `start` to the command's target (scaled by the voice volume, through the volume curve) over the
 * command's time (ms or ticks, converted in place by the callee) */
u8 pp_synth_volume_ramp_start(VoiceState *state, MacroCommand *command, u32 start)
{
    u32 target;
    s32 milliseconds;
    u16 curve;
    state->volume_ramp_time = (u16)(command->word1 >> 16);
    if ((u8)(command->word1 >> 8) & 1)
        pp_sndConvertMs(&state->volume_ramp_time);
    else
        pp_sndConvertTicks(&state->volume_ramp_time, state);
    milliseconds = pp_sndConvert2Ms(state->volume_ramp_time);
    if (milliseconds == 0)
        milliseconds = 1;
    target = ((u8)(command->word0 >> 8) * state->volume30) >> 7;
    target = target + (u32)((u8)(command->word0 >> 16) << 16);
    if (target > 8323072)
        target = 8323072;
    curve = (u16)(((u8)(command->word0 >> 24) << 8) | (u8)command->word1);
    target = pp_synth_volume_curve(target, curve);
    state->volume_target = target;
    state->volume_delta = pp_div_s32((s32)(target - start), milliseconds);
    state->volume30 = start;
    state->flags |= 131072;
    return 0;
}

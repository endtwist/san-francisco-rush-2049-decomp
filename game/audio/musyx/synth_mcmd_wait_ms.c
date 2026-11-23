/*
 * synth_mcmd_wait_ms — SoundMacro command 0x07 (WAIT_MS): marks the
 * command's time as milliseconds and runs synth_mcmd_wait.
 *
 * ROM: 0x80021B9C (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u8 pp_synth_mcmd_wait(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_wait_ms(VoiceState *state, MacroCommand *command);

/* Byte 6 of the command (bits 8 to 15 of its second word) is the "milliseconds" option of WAIT. */
u8 pp_synth_mcmd_wait_ms(VoiceState *state, MacroCommand *command)
{
    command->word1 = (command->word1 & 0xFFFF00FFu) | 0x00000100u;
    return (u8)pp_synth_mcmd_wait(state, command);
}

/*
 * synth_mcmd_split_vel — SoundMacro command 0x03 (SPLITVEL): if the voice's
 * velocity (top bits of its volume, volume) is at least the given
 * value, continues at a step of another macro.
 *
 * ROM: 0x80021CDC (128 bytes)
 */
#include "native/types.h"
#include "musyx.h"

u8 pp_synth_mcmd_split_vel(VoiceState *state, MacroCommand *command)
{
    u8 *address;
    if ((state->volume >> 16) >= (u8)(command->word0 >> 8)) {
        if ((address = pp_dataGetMacro((u16)(command->word0 >> 16))) != NULL) {
            (state->macro_start = address);
            (state->macro_cursor = address + (command->word1 & 0xFFFF) * 8u);
        }
    }
    return 0;
}

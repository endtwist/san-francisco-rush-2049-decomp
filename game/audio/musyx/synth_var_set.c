/*
 * synth_var_set — MusyX synth: writes a SoundMacro variable.
 *
 * With `isController` set it writes controller `index` of the voice
 * (inpSetExCtrl); otherwise `index` (0 to 31) selects a per-voice variable
 * (0 to 15, the voice's s16 variable array) or a global one (16 to 31,
 * synth_global_variables).
 *
 * ROM: 0x80023B50 (140 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_inpSetExCtrl(const VoiceState *voice, u8 controller, s16 value);

void pp_synth_var_set(VoiceState *voice, u8 isController, u8 index, s16 value);

void pp_synth_var_set(VoiceState *voice, u8 isController, u8 index, s16 value)
{
    if (isController) {
        pp_inpSetExCtrl(voice, index, value);
    } else {
        index = (u8)(index & 31);
        if (index < 16)
            voice->variables[index] = value;
        else
            synth_global_variables[index - 16] = value;
    }
}

/*
 * synth_var_get — MusyX synth: reads a SoundMacro variable.
 *
 * With `isController` set it reads controller `index` of the voice
 * (inpGetExCtrl()); otherwise `index` (0 to 31) selects a per-voice variable
 * (0 to 15, the voice's s16 variable array) or a global one (16 to 31,
 * synth_global_variables).
 *
 * ROM: 0x80023AD4 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u16 pp_inpGetExCtrl(const VoiceState *voice, u8 controller);

s16 pp_synth_var_get(VoiceState *voice, u8 isController, u8 index);

s16 pp_synth_var_get(VoiceState *voice, u8 isController, u8 index)
{
    s32 value;
    if (isController)
        return (s16)(u16)pp_inpGetExCtrl(voice, index);
    index = (u8)(index & 31);
    value = index < 16 ? (s32)voice->variables[index] : (s32)synth_global_variables[index - 16];
    return (s16)value;
}

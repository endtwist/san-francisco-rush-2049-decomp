/*
 * synth_input_select — MusyX synth: adds a controller source to a voice's
 * input definition.
 *
 * Used by the SoundMacro *_SELECT commands. `flag` is the bit in the voice's
 * flags that marks the input as customised: the first command after the flag
 * is clear (or any command with combine mode 0) empties the definition and
 * sets it. A source (translated controller number, combine mode, scale =
 * percent * 256 / 100) is then appended if fewer than 4 are present.
 *
 * ROM: 0x80023754 (196 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"
#include "native/nat_audio_types.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
u8 pp_inpTranslateExCtrl(u8 controller);

void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);

/* synth_input_select @ 0x80023754: appends a controller source to a control input of the voice. `flag` is the bit of the voice's flags that marks
 * the input as customised: the first command after the flag is clear (or any command with combine mode 0) empties the input and sets the flag. */
void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag)
{
    u8 combination;
    u8 index;
    combination = (u8)command->word1;
    if (!(state->flags & flag) || combination == 0) {
        state->flags = state->flags | flag;
        control->count = 0;
    }
    if (control->count < 4) {
        index = control->count++;
        control->source[NAT_IDX(index, 4)].controller = (u8)pp_inpTranslateExCtrl((u8)(command->word0 >> 8));
        control->source[index].combine = combination;
        control->source[index].scale = (s16)pp_div_s32((s16)(command->word0 >> 16) * 256, 100);
    }
}

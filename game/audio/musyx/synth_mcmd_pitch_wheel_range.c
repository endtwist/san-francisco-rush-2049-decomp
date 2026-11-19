/*
 * synth_mcmd_pitch_wheel_range — SoundMacro command 0x33 (PITCHWHEEL_R):
 * stores the pitch wheel range bytes of the voice (offsets 0x6A and 0x6B)
 * from the command.
 *
 * ROM: 0x800225DC (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_pitch_wheel_range(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_pitch_wheel_range(VoiceState *state, MacroCommand *command)
{
    {
        (state->bend_range_down = (u8)(command->word0 >> 16));
        (state->bend_range_up = (u8)(command->word0 >> 8));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_pitch_wheel_range(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_pitch_wheel_range((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_pitch_wheel_range = { "synth_mcmd_pitch_wheel_range", 0x800225DCu, "ii", 'i', 8, pp_thunk_synth_mcmd_pitch_wheel_range, 'g' };

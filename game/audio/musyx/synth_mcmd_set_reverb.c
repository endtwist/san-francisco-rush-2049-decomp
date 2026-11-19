/*
 * synth_mcmd_set_reverb — SoundMacro command 0x34: stores the voice's reverb
 * scale (offset 0x99) and offset (offset 0x9A) from the command.
 *
 * ROM: 0x80023734 (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_set_reverb(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_set_reverb(VoiceState *state, MacroCommand *command)
{
    {
        (state->depth99 = (u8)(command->word0 >> 8));
        (state->flag9A = (u8)(command->word0 >> 16));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_set_reverb(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_reverb((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_reverb = { "synth_mcmd_set_reverb", 0x80023734u, "ii", 'i', 8, pp_thunk_synth_mcmd_set_reverb, 'g' };

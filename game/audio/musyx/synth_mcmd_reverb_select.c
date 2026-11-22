/*
 * synth_mcmd_reverb_select — SoundMacro command 0x46 (REVERB_SELECT): adds a
 * source to the voice's reverb input (offset 340).
 *
 * ROM: 0x80023920 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);
u8 pp_synth_mcmd_reverb_select(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_reverb_select(VoiceState *state, MacroCommand *command)
{
    pp_synth_input_select(state, &state->input[8], command, 33554432);
    return 0;
}

PPRet pp_thunk_synth_mcmd_reverb_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_reverb_select((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_reverb_select = { "synth_mcmd_reverb_select", 0x80023920u, "ii", 'i', 8, pp_thunk_synth_mcmd_reverb_select, 'g' };

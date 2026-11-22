/*
 * synth_mcmd_envelope — SoundMacro command 0x0F (ENVELOPE): starts a volume
 * ramp from the voice's current volume.
 *
 * ROM: 0x80023520 (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "../nat_frame.h"
#include "rom_calls.h"
u8 pp_synth_volume_ramp_start(VoiceState *state, MacroCommand *command, u32 start);

u8 pp_synth_mcmd_envelope(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_envelope(VoiceState *state, MacroCommand *command)
{
    return (u8)pp_synth_volume_ramp_start(state, command, state->volume30);
}

PPRet pp_thunk_synth_mcmd_envelope(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_envelope((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_envelope = { "synth_mcmd_envelope", 0x80023520u, "ii", 'i', 8, pp_thunk_synth_mcmd_envelope, 'g' };

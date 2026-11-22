/*
 * synth_mcmd_end — SoundMacro command 0x00 (END): removes the voice from the
 * public id chains and frees it. Returns 1, which ends the voice's time
 * slice.
 *
 * ROM: 0x80021BC0 (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_vidRemoveVoiceReferences(VoiceState *state);
void pp_voiceFree(VoiceState *state);

u8 pp_synth_mcmd_end(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_end(VoiceState *state, cmd_t *command)
{
    (void)command;
    pp_vidRemoveVoiceReferences(state);
    pp_voiceFree(state);
    return 1;
}

PPRet pp_thunk_synth_mcmd_end(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_end((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_end = { "synth_mcmd_end", 0x80021BC0u, "ii", 'i', 8, pp_thunk_synth_mcmd_end, 'g' };

/*
 * synth_mcmd_set_age_count — SoundMacro command 0x31 (SET_AGECOUNT): sets
 * the voice's age counter (offset 0x28) to the command's u16 value shifted
 * left by 15.
 *
 * ROM: 0x8002243C (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_set_age_count(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_set_age_count(VoiceState *state, cmd_t *command)
{
    state->age_count = (u32)((u16)(command->unk_0 >> 16) << 15);
    return 0;
}

PPRet pp_thunk_synth_mcmd_set_age_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_age_count((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_age_count = { "synth_mcmd_set_age_count", 0x8002243Cu, "ii", 'i', 8, pp_thunk_synth_mcmd_set_age_count, 'g' };

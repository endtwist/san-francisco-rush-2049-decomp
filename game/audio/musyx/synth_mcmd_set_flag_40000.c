/*
 * synth_mcmd_set_flag_40000 — SoundMacro command 0x35: sets flag 0x40000 in
 * the voice's flag word (offset 0x24).
 *
 * ROM: 0x80023710 (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_set_flag_40000(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_set_flag_40000(VoiceState *state, cmd_t *command)
{
    (void)command;
    state->flags |= 262144;
    return 0;
}

PPRet pp_thunk_synth_mcmd_set_flag_40000(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_flag_40000((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_flag_40000 = { "synth_mcmd_set_flag_40000", 0x80023710u, "ii", 'i', 8, pp_thunk_synth_mcmd_set_flag_40000, 'g' };

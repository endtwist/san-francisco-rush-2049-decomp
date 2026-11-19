/*
 * synth_mcmd_untrap_event — SoundMacro command 0x29 (UNTRAP_EVENT): clears
 * the trap target (offsets 0x1C and 0x20).
 *
 * ROM: 0x80021F68 (28 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_untrap_event(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_untrap_event(VoiceState *state, cmd_t *command)
{
    (void)command;
    state->trap20 = 0;
    state->trap1C = 0;
    return 0;
}

PPRet pp_thunk_synth_mcmd_untrap_event(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_untrap_event((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_untrap_event = { "synth_mcmd_untrap_event", 0x80021F68u, "ii", 'i', 8, pp_thunk_synth_mcmd_untrap_event, 'g' };

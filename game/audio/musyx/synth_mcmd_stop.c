/*
 * synth_mcmd_stop — SoundMacro command 0x01 (STOP): returns to the position
 * saved by GOTO (offsets 8 and 0xC) if the command asks for it and one
 * exists; otherwise ends the voice like END and returns 1.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80021BC0 (48 bytes)  synth_mcmd_end
 * ROM: 0x80021BF0 (104 bytes)  synth_mcmd_stop
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"

static u8 pp_synth_mcmd_end(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_stop(VoiceState *state, MacroCommand *command);

static u8 pp_synth_mcmd_end(VoiceState *state, MacroCommand *command)
{
    {
        vidRemoveVoiceReferences(nat_map_n64(state));
        voiceFree(nat_map_n64(state));
        return 1;
    }
}

u8 pp_synth_mcmd_stop(VoiceState *nat_map_n64(state), MacroCommand *nat_map_n64(command))
{
    {
        if (((command->word0 >> 8) & 255) == 0 || state->saved08 == 0)
            {
                return pp_synth_mcmd_end(nat_map_n64(state), nat_map_n64(command));
            }
        (state->command00 = state->saved08);
        (state->current04 = state->saved0C);
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_stop((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_stop = { "synth_mcmd_stop", 0x80021BF0u, "ii", 'i', 8, pp_thunk_synth_mcmd_stop, 'g' };

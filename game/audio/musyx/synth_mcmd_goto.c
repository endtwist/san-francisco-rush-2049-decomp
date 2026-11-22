/*
 * synth_mcmd_goto — SoundMacro command 0x06 (GOTO): jumps to a step of
 * another macro.
 *
 * Saves the current macro and position (offsets 8 and 0xC) so a later STOP
 * can return, then continues at the given step of the macro with the given
 * id. If that macro does not exist the voice ends.
 *
 * ROM: 0x80021E74 (148 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u32 pp_dataGetMacro(u16 key);
u8 pp_synth_mcmd_end(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_goto(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_goto(VoiceState *state, MacroCommand *command)
{
    {
        u32 address;
        if ((address = pp_dataGetMacro((u16)(command->word0 >> 16))) != 0)
            {
                (state->saved08 = state->command00);
                (state->saved0C = state->current04);
                (state->command00 = address);
                (state->current04 = address + (command->word1 & 65535) * 8u);
                return 0;
            }
        return (u8)pp_synth_mcmd_end(state, command);
    }
}

PPRet pp_thunk_synth_mcmd_goto(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_goto((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_goto = { "synth_mcmd_goto", 0x80021E74u, "ii", 'i', 8, pp_thunk_synth_mcmd_goto, 'g' };

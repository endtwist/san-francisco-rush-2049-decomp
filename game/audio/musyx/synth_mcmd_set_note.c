/*
 * synth_mcmd_set_note — SoundMacro command 0x19 (SETNOTE): sets the voice's
 * note (7 bits) and detune from the command, updates the channel's last note
 * if this is the last started voice, then waits like WAIT with a 0 argument.
 *
 * ROM: 0x800225FC (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value);
s32 pp_voiceIsLastStarted(VoiceState *voice);
u8 pp_synth_mcmd_wait(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_set_note(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_set_note(VoiceState *state, cmd_t *command)
{
    state->key = (u16)((u8)(command->unk_0 >> 8) & 127);
    state->cents = (s8)(command->unk_0 >> 16);
    if (pp_voiceIsLastStarted(state))
        pp_inpSetMidiLastNote(state->channel, state->set, (u8)state->key);
    command->unk_0 = 4;
    return (u8)pp_synth_mcmd_wait(state, command);
}

PPRet pp_thunk_synth_mcmd_set_note(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_note((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_note = { "synth_mcmd_set_note", 0x800225FCu, "ii", 'i', 8, pp_thunk_synth_mcmd_set_note, 'g' };

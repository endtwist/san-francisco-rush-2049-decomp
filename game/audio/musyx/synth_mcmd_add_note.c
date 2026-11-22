/*
 * synth_mcmd_add_note — SoundMacro command 0x18 (ADDNOTE): sets the note to
 * the current note (or, if the command's flag byte is non-zero, the original
 * note) plus a signed byte, clamped to 0..127, sets the detune, updates the
 * channel's last note if this is the last started voice, then waits like
 * WAIT with a 0 argument.
 *
 * ROM: 0x80022678 (292 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value);
s32 pp_voiceIsLastStarted(VoiceState *voice);
u8 pp_synth_mcmd_wait(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_add_note(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_add_note(VoiceState *state, cmd_t *command)
{
    if ((u8)(command->unk_0 >> 24) == 0) {
        state->key = (u16)(state->key + (s8)(u8)(command->unk_0 >> 8));
    } else {
        state->key = (u16)(state->base_key + (s8)(u8)(command->unk_0 >> 8));
    }
    state->key = (u16)((s16)state->key < 0 ? 0 : (state->key > 127 ? 127 : (s32)state->key));
    state->cents = (s8)(command->unk_0 >> 16);
    if (pp_voiceIsLastStarted(state)) {
        pp_inpSetMidiLastNote(state->channel, state->set, (u8)state->key);
    }
    command->unk_0 = 4;
    return (u8)pp_synth_mcmd_wait(state, command);
}

PPRet pp_thunk_synth_mcmd_add_note(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_add_note((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_add_note = { "synth_mcmd_add_note", 0x80022678u, "ii", 'i', 8, pp_thunk_synth_mcmd_add_note, 'g' };

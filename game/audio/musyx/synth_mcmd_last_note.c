/*
 * synth_mcmd_last_note — SoundMacro command 0x1A (LASTNOTE): sets the note
 * to the channel's previous note (offset 0xC1) plus a signed byte, clamped
 * to 0..127, sets the detune, updates the channel's last note and then waits
 * like WAIT with a 0 argument.
 *
 * ROM: 0x8002279C (216 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
u8 pp_synth_mcmd_wait(VoiceState *state, cmd_t *command);
void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value);

u8 pp_synth_mcmd_last_note(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_last_note(VoiceState *state, MacroCommand *command)
{
    state->key = (u16)(state->original_key + (s8)(u8)(command->word0 >> 8));
    state->key = (u16)((s16)state->key < 0 ? 0 : (state->key > 127 ? 127 : (s32)state->key));
    state->cents = (s8)(command->word0 >> 16);
    if (state->channel != 255)
        pp_inpSetMidiLastNote(state->channel, state->set, (u8)state->key);
    command->word0 = 4;
    return (u8)pp_synth_mcmd_wait(state, command);
}

PPRet pp_thunk_synth_mcmd_last_note(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_last_note((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_last_note = { "synth_mcmd_last_note", 0x8002279Cu, "ii", 'i', 8, pp_thunk_synth_mcmd_last_note, 'g' };

/*
 * synth_mcmd_play_macro — SoundMacro command 0x08 (PLAYMACRO): starts
 * another macro as a child voice.
 *
 * The new macro id and step come from the command; its key is the voice's
 * original note plus a signed byte (clamped, with bit 7 kept for external
 * voices). It is started with macStart() with this voice's volume, pan,
 * channel, set, section and group and linked in as this voice's child (an
 * existing child is chained behind it). An external voice also copies its
 * controllers to the child (synth_fx_ctrls_copy).
 *
 * ROM: 0x80022160 (452 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
void pp_synth_fx_ctrls_copy(VoiceState *destination, VoiceState *source);
u32 pp_macStart(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 start, u8 group);

u8 pp_synth_mcmd_play_macro(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_play_macro(VoiceState *state, MacroCommand *command)
{
    u32 macro;
    s32 key;
    u32 child;
    macro = (u8)(command->word1 >> 24) | ((command->word0 >> 16) << 16) | (u32)((u8)(command->word1 >> 16) << 8);
    key = state->base_key + (s8)(u8)(command->word0 >> 8);
    key = key < 0 ? 0 : (key > 127 ? 127 : key);
    if (state->external4C)
        key = key | 128;
    state->activeBD = 1;
    child = pp_macStart(macro, state->allocationBA, (u8)key, (u8)(state->volume30 >> 16), (u8)(state->panning38 >> 16), state->channel, state->set, (u16)command->word1, state->volume_curve, 0, state->groupBE);
    state->activeBD = 0;
    if (child != 4294967295u) {
        synth_voice_table[NAT_IDX((u8)child, 32)].parent_identifier = state->identifier;
        if (state->next_identifier != 4294967295u) {
            synth_voice_table[NAT_IDX((u8)child, 32)].next_identifier = state->next_identifier;
            synth_voice_table[NAT_IDX((u8)state->next_identifier, 32)].parent_identifier = child;
        }
        state->next_identifier = child;
        if (state->external4C)
            pp_synth_fx_ctrls_copy(&synth_voice_table[NAT_IDX((u8)child, 32)], state);
    }
    return 0;
}

PPRet pp_thunk_synth_mcmd_play_macro(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_play_macro((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_play_macro = { "synth_mcmd_play_macro", 0x80022160u, "ii", 'i', 8, pp_thunk_synth_mcmd_play_macro, 'g' };

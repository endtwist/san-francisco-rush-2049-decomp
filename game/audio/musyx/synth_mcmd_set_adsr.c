/*
 * synth_mcmd_set_adsr — SoundMacro command 0x0C (SETADSR): loads an
 * envelope.
 *
 * Fetches the curve named in the command (pp_dataGetCurve()), byte-swaps its
 * four u16 fields (attack, decay, sustain, release), hands them to
 * hwSetADSR for the voice's hardware voice and sets flag 0x200. Does
 * nothing if the curve is missing.
 *
 * ROM: 0x80022F24 (232 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
const u8 *pp_dataGetCurve(u16 key);
void pp_hwSetADSR(s32 index, const u16 *data);

u8 pp_synth_mcmd_set_adsr(VoiceState *state, MacroCommand *command);

/* The envelope is four big-endian halfwords of the sound group (attack, decay, sustain, release) that the game stores little-endian
 * inside the big-endian file: each is read and byte swapped, and the four go to hwSetADSR as u16. */
u8 pp_synth_mcmd_set_adsr(VoiceState *state, MacroCommand *command)
{
    const u8 *curve;
    u16 envelope[4];
    s32 i;
    curve = pp_dataGetCurve((u16)(command->word0 >> 8));
    if (curve != NULL) {
        for (i = 0; i < 4; i++) {
            u16 value = mxr_be16(curve + i * 2);
            envelope[i] = (u16)((value >> 8) | (value << 8));
        }
        pp_hwSetADSR(state->identifier & 255, envelope);
        state->flags |= 512;
    }
    return 0;
}

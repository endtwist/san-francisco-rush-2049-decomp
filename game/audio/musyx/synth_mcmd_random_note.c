/*
 * synth_mcmd_random_note — SoundMacro command 0x17 (RNDNOTE): picks a random
 * note.
 *
 * The range is either absolute (two notes in the command) or relative to the
 * current note, clamped to 0..127; the detune is the command's value or a
 * random one from -100 to 100. The command is rewritten in place as a
 * SETNOTE with the result and executed by synth_mcmd_set_note.
 *
 * ROM: 0x80023564 (428 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u16 pp_sndRand(void);
u8 pp_synth_mcmd_set_note(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_random_note(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_random_note(VoiceState *state, MacroCommand *command)
{
    u8 low;
    u8 high;
    u8 temporary;
    s16 lower;
    s16 upper;
    u8 detune;
    u32 randomDetune;
    randomDetune = command->word1 & 255;
    if ((u8)(command->word1 >> 8) == 0) {
        low = (u8)(command->word0 >> 8);
        high = (u8)(command->word0 >> 24);
        if (low > high) {
            temporary = low;
            low = high;
            high = temporary;
        }
    } else {
        lower = (s16)(state->key - (u8)(command->word0 >> 8));
        upper = (s16)(state->key + (u8)(command->word0 >> 24));
        low = (u8)(lower < 0 ? 0 : (lower > 127 ? 127 : (s32)lower));
        high = (u8)(upper < 0 ? 0 : (upper > 127 ? 127 : (s32)upper));
    }
    if (randomDetune)
        detune = (u8)(pp_rem_s32((u16)pp_sndRand(), 201) - 100);
    else
        detune = (u8)(command->word0 >> 16);
    command->word0 = (u32)((detune << 16) | 25 | ((low + pp_rem_s32((u16)pp_sndRand(), high - low + 1)) * 256));
    command->word1 = 0;
    pp_synth_mcmd_set_note(state, command);
    return 0;
}

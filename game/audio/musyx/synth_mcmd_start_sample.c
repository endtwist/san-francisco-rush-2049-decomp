/*
 * synth_mcmd_start_sample — SoundMacro command 0x10 (STARTSAMPLE): starts a
 * sample on the voice's hardware voice.
 *
 * Looks the sample up with dataGetSample(); nothing happens if it is
 * missing. The start offset is, by the command's mode, a fixed value, the
 * value scaled by (127 - velocity) / 127, scaled by velocity / 127, or 0,
 * and is kept below the sample length. The hardware voice is set up with
 * hwInitSamplePlayback() (with the default envelope unless SETADSR set one,
 * flag 0x200), the sample info and address are stored in the voice (sample_pitch
 * and sample_data) and flag 0x20 (start pending) is set.
 *
 * Native: the sample is the SampleInfo record sample_info (the lookup's out parameter, handed on to hwInitSamplePlayback), the voice
 * state and the command are typed records; the two words stored into the voice are the SampleInfo's rate word and its data word
 * (the data word is the sample's SampleSource word, nl_samplebank.h).
 *
 * ROM: 0x80022874 (460 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u8 pp_synth_mcmd_start_sample(VoiceState *state, MacroCommand *command)
{
    if (pp_dataGetSample((u16)(command->word0 >> 8), &sample_info) == 0) {
        switch ((s32)(u8)(command->word0 >> 24)) {
        case 0:
            sample_info.offset = command->word1;
            break;
        case 1:
            sample_info.offset = pp_div_u32(command->word1 * (127u - (state->volume >> 16)), 127u);
            break;
        case 2:
            sample_info.offset = pp_div_u32(command->word1 * (state->volume >> 16), 127u);
            break;
        default:
            sample_info.offset = 0;
        }
        if (sample_info.offset >= sample_info.length)
            sample_info.offset = sample_info.length - 1;
        pp_hwInitSamplePlayback(state->identifier & 0xFF, &sample_info, (u8)((state->flags & 0x200) == 0));
        state->sample_pitch = sample_info.frequency;
        state->sample_data = sample_info.data;
        state->flags |= 32;
    }
    return 0;
}

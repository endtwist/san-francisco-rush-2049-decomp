/*
 * synth_mcmd_start_sample — SoundMacro command 0x10 (STARTSAMPLE): starts a
 * sample on the voice's hardware voice.
 *
 * Looks the sample up with dataGetSample(); nothing happens if it is
 * missing. The start offset is, by the command's mode, a fixed value, the
 * value scaled by (127 - velocity) / 127, scaled by velocity / 127, or 0,
 * and is kept below the sample length. The hardware voice is set up with
 * hwInitSamplePlayback() (with the default envelope unless SETADSR set one,
 * flag 0x200), the sample info and address are stored in the voice (offsets
 * 0x5C and 0x58) and flag 0x20 (start pending) is set.
 *
 * Native: the sample is the SampleInfo record unk_80056208 (the lookup's out parameter, handed on to hwInitSamplePlayback), the voice
 * state and the command are typed records; the two words stored into the voice are the SampleInfo's rate word and its data word
 * (the data word is the sample's SampleSource word, nl_samplebank.h).
 *
 * ROM: 0x80022874 (460 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_hwInitSamplePlayback(u32 index, const unk_80056208_t *sample, u8 reset);
s32 pp_dataGetSample(u16 identifier, unk_80056208_t *sample);

u8 pp_synth_mcmd_start_sample(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_start_sample(VoiceState *state, cmd_t *command)
{
    if (pp_dataGetSample((u16)(command->unk_0 >> 8), &unk_80056208) == 0) {
        switch ((s32)(u8)(command->unk_0 >> 24)) {
        case 0:
            unk_80056208.offset = command->unk_4;
            break;
        case 1:
            unk_80056208.offset = pp_div_u32(command->unk_4 * (127u - (state->volume30 >> 16)), 127u);
            break;
        case 2:
            unk_80056208.offset = pp_div_u32(command->unk_4 * (state->volume30 >> 16), 127u);
            break;
        default:
            unk_80056208.offset = 0;
        }
        if (unk_80056208.offset >= unk_80056208.length)
            unk_80056208.offset = unk_80056208.length - 1;
        pp_hwInitSamplePlayback(state->identifier & 255, &unk_80056208, (u8)((state->flags & 512) == 0));
        state->pitch5C = unk_80056208.frequency;
        state->sample_data58 = unk_80056208.data;
        state->flags |= 32;
    }
    return 0;
}

PPRet pp_thunk_synth_mcmd_start_sample(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_start_sample((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_start_sample = { "synth_mcmd_start_sample", 0x80022874u, "ii", 'i', 8, pp_thunk_synth_mcmd_start_sample, 'g' };

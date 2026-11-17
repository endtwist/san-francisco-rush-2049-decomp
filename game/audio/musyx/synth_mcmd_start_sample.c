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
 * ROM: 0x80022874 (460 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_start_sample(u32 state, u32 command);

u8 pp_synth_mcmd_start_sample(u32 state, u32 command)
{
    {
        if ((s32)pp_call_i(0x80016CF0u, "ii", "dataGetSample", 2, pp_ai((u16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8)), pp_ai(0x80056208u)) == 0)
            {
                switch ((s32)(u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 24))
                    {
                        case 0:
                            pp_st_u32(0x80056208u + 8 /*SampleInfo.offset*/, pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u));
                        break;
                        case 1:
                            pp_st_u32(0x80056208u + 8 /*SampleInfo.offset*/, pp_div_u32(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) * (127u - (pp_ld_u32(state + 48 /*MacroState.volume30*/) >> 16)), 127u));
                        break;
                        case 2:
                            pp_st_u32(0x80056208u + 8 /*SampleInfo.offset*/, pp_div_u32(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) * (pp_ld_u32(state + 48 /*MacroState.volume30*/) >> 16), 127u));
                        break;
                        default:
                            pp_st_u32(0x80056208u + 8 /*SampleInfo.offset*/, 0);
                    }
                if (pp_ld_u32(0x80056208u + 8 /*SampleInfo.offset*/) >= pp_ld_u32(0x80056208u + 12 /*SampleInfo.length*/))
                    {
                        pp_st_u32(0x80056208u + 8 /*SampleInfo.offset*/, pp_ld_u32(0x80056208u + 12 /*SampleInfo.length*/) - 1);
                    }
                pp_call_v(0x800146B4u, "iii", "hwInitSamplePlayback", 3, pp_ai(pp_ld_u32(state + 96 /*MacroState.identifier60*/) & 255), pp_ai(0x80056208u), pp_ai((u8)((pp_ld_u32(state + 36 /*MacroState.flags24*/) & 512) == 0)));
                pp_st_u32(state + 92 /*MacroState.sampleInfo5C*/, pp_ld_u32(0x80056208u + 0 /*SampleInfo.info*/));
                pp_st_u32(state + 88 /*MacroState.sampleAddress58*/, pp_ld_u32(0x80056208u + 4 /*SampleInfo.address*/));
                pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) | 32);
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_start_sample(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_start_sample(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_start_sample = { "synth_mcmd_start_sample", 0x80022874u, "ii", 'i', 8, pp_thunk_synth_mcmd_start_sample, 'g' };

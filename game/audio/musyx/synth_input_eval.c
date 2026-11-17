/*
 * synth_input_eval — MusyX synth: evaluates one controller input definition
 * for a voice.
 *
 * A definition holds up to 4 sources of 4 bytes {controller, combine mode,
 * scale (s16)}. Each source reads its controller (a MIDI controller of the
 * voice's channel and set, or LFO 160 or 161) as a 14-bit value, multiplies
 * it by scale / 256 and merges it with the running value: mode 0 replaces, 1
 * adds, 2 multiplies. The centred controllers (1, 10, 128, 131, 132 and the
 * LFOs) are handled as signed values around 8192 and clamped to -8192..8191;
 * the others are clamped to 0x3FFF. Returns the result as 0..0x3FFF.
 *
 * ROM: 0x80021150 (728 bytes)
 */
#include "pp_rt.h"

u16 pp_synth_input_eval(u32 voice, u32 input);

u16 pp_synth_input_eval(u32 voice, u32 input)
{
    {
        u32 i;
        u32 value;
        u8 controller;
        s32 tmp;
        s32 combined;
        for (value = 0, i = 0; i < pp_ld_u8(input + 16 /*ControlInput.count*/); ++i)
            {
                controller = pp_ld_u8(input + 0 /*ControlInput.source*/ + i * 4u + 0 /*ControlSource.controller*/);
                if (controller == 128 || controller == 1 || controller == 10 || controller == 160 || controller == 161 || controller == 131 || controller == 132)
                    {
                        switch ((s32)controller)
                            {
                                case 160:
                                    tmp = pp_ld_s16(voice + 368 /*VoiceState.lfo170*/);
                                tmp = tmp + tmp;
                                break;
                                case 161:
                                    tmp = pp_ld_s16(voice + 380 /*VoiceState.lfo17C*/);
                                tmp = tmp + tmp;
                                break;
                                default:
                                    tmp = (u16)pp_call_i(0x80020A04u, "iii", "inpGetMidiCtrl", 3, pp_ai(controller), pp_ai(pp_ld_u8(voice + 74 /*VoiceState.channel4A*/)), pp_ai(pp_ld_u8(voice + 75 /*VoiceState.set4B*/))) - 8192;
                                break;
                            }
                        tmp = (s32)((u32)(s32)pp_ld_s16(input + 0 /*ControlInput.source*/ + i * 4u + 2 /*ControlSource.scale*/) * (u32)tmp) >> 8;
                        tmp = tmp < -8192 ? -8192 : (tmp > 8191 ? 8191 : tmp);
                        switch ((s32)pp_ld_u8(input + 0 /*ControlInput.source*/ + i * 4u + 1 /*ControlSource.combine*/))
                            {
                                case 0:
                                    combined = tmp;
                                break;
                                case 1:
                                    combined = (s32)(value + (u32)tmp - 8192);
                                combined = combined < -8192 ? -8192 : (combined > 8191 ? 8191 : combined);
                                break;
                                case 2:
                                    combined = (s32)((value - 8192) * (u32)tmp) >> 13;
                                combined = combined < -8192 ? -8192 : (combined > 8191 ? 8191 : combined);
                                break;
                            }
                        value = (u32)(combined + 8192);
                    }
                else
                    {
                        tmp = (u16)pp_call_i(0x80020A04u, "iii", "inpGetMidiCtrl", 3, pp_ai(controller), pp_ai(pp_ld_u8(voice + 74 /*VoiceState.channel4A*/)), pp_ai(pp_ld_u8(voice + 75 /*VoiceState.set4B*/)));
                        tmp = (s32)((u32)(s32)pp_ld_s16(input + 0 /*ControlInput.source*/ + i * 4u + 2 /*ControlSource.scale*/) * (u32)tmp) >> 8;
                        if (tmp > 16383)
                            tmp = 16383;
                        switch ((s32)pp_ld_u8(input + 0 /*ControlInput.source*/ + i * 4u + 1 /*ControlSource.combine*/))
                            {
                                case 0:
                                    value = (u32)tmp;
                                break;
                                case 1:
                                    value = value + (u32)tmp;
                                value = value > 16383 ? (u32)16383 : value;
                                break;
                                case 2:
                                    value = (value * (u32)tmp) >> 14;
                                value = value > 16383 ? (u32)16383 : value;
                                break;
                            }
                    }
            }
        return (u16)value;
    }
}

PPRet pp_thunk_synth_input_eval(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_input_eval(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_input_eval = { "synth_input_eval", 0x80021150u, "ii", 'i', 16, pp_thunk_synth_input_eval, 'g' };

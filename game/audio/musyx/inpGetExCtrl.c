/*
 * inpGetExCtrl — MusyX input layer: reads a controller for a voice.
 *
 * The controller number is translated with inpTranslateExCtrl(). The LFO
 * codes 160 and 161 return the voice's LFO values as 14-bit numbers centred
 * on 8192; anything else is read from the voice's MIDI channel and set
 * (offsets 74 and 75), or 0 if the voice has no channel (255).
 *
 * ROM: 0x800215A8 (180 bytes)
 */
#include "pp_rt.h"

u16 pp_inpGetExCtrl(u32 voice, u8 controller);

u16 pp_inpGetExCtrl(u32 voice, u8 controller)
{
    {
        u16 value;
        switch ((s32)(u8)pp_call_i(0x80021548u, "i", "inpTranslateExCtrl", 1, pp_ai(controller)))
            {
                case 160:
                    value = (u16)(pp_ld_s16(voice + 368 /*VoiceState.lfo170*/) * 2 + 8192);
                break;
                case 161:
                    value = (u16)(pp_ld_s16(voice + 380 /*VoiceState.lfo17C*/) * 2 + 8192);
                break;
                default:
                    value = (u16)(pp_ld_u8(voice + 74 /*VoiceState.channel4A*/) != 255 ? (s32)(u16)pp_call_i(0x80020A04u, "iii", "inpGetMidiCtrl", 3, pp_ai(controller), pp_ai(pp_ld_u8(voice + 74 /*VoiceState.channel4A*/)), pp_ai(pp_ld_u8(voice + 75 /*VoiceState.set4B*/))) : 0);
                break;
            }
        return value;
    }
}

PPRet pp_thunk_inpGetExCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetExCtrl(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetExCtrl = { "inpGetExCtrl", 0x800215A8u, "ii", 'i', 16, pp_thunk_inpGetExCtrl, 'g' };

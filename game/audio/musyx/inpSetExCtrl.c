/*
 * inpSetExCtrl — MusyX input layer: writes a controller for a voice.
 *
 * The value is clamped to 0..0x3FFF and stored as a 14-bit controller on the
 * voice's channel and set (offsets 74 and 75), unless the voice has no
 * channel (255) or the translated controller is an LFO code (160, 161),
 * which are ignored.
 *
 * ROM: 0x8002165C (164 bytes)
 */
#include "pp_rt.h"

void pp_inpSetExCtrl(u32 voice, u8 controller, s16 value);

void pp_inpSetExCtrl(u32 voice, u8 controller, s16 value)
{
    {
        value = (s16)(value < 0 ? 0 : (value > 16383 ? 16383 : (s32)value));
        switch ((s32)(u8)pp_call_i(0x80021548u, "i", "inpTranslateExCtrl", 1, pp_ai(controller)))
            {
                case 160:
                    case 161:
                        break;
                default:
                    if (pp_ld_u8(voice + 74 /*VoiceState.channel4A*/) != 255)
                        {
                            pp_call_v(0x800206ACu, "iiii", "inpSetMidiCtrl14", 4, pp_ai(controller), pp_ai(pp_ld_u8(voice + 74 /*VoiceState.channel4A*/)), pp_ai(pp_ld_u8(voice + 75 /*VoiceState.set4B*/)), pp_ai((u16)value));
                        }
                break;
            }
    }
}

PPRet pp_thunk_inpSetExCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpSetExCtrl(a[0].v.i, (u8)a[1].v.i, (s16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_inpSetExCtrl = { "inpSetExCtrl", 0x8002165Cu, "iii", 'v', 32, pp_thunk_inpSetExCtrl, 'g' };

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
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_inpSetMidiCtrl14(u8 controller, u8 channel, u8 set, u16 value);
u8 pp_inpTranslateExCtrl(u8 controller);

void pp_inpSetExCtrl(const VoiceState *voice, u8 controller, s16 value);

void pp_inpSetExCtrl(const VoiceState *voice, u8 controller, s16 value)
{
    value = (s16)(value < 0 ? 0 : (value > 16383 ? 16383 : (s32)value));
    switch ((s32)(u8)pp_inpTranslateExCtrl(controller)) {
    case 160:
    case 161:
        break;
    default:
        if (voice->channel != 255) {
            pp_inpSetMidiCtrl14(controller, voice->channel, voice->set, (u16)value);
        }
        break;
    }
}

PPRet pp_thunk_inpSetExCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpSetExCtrl((const VoiceState *)nat_ptr(a[0].v.i), (u8)a[1].v.i, (s16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_inpSetExCtrl = { "inpSetExCtrl", 0x8002165Cu, "iii", 'v', 32, pp_thunk_inpSetExCtrl, 'g' };

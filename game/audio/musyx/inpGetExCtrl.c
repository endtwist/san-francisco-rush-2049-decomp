/*
 * inpGetExCtrl — MusyX input layer: reads a controller for a voice.
 *
 * The controller number is translated with pp_inpTranslateExCtrl(). The LFO
 * codes 160 and 161 return the voice's LFO values as 14-bit numbers centred
 * on 8192; anything else is read from the voice's MIDI channel and set
 * (offsets 74 and 75), or 0 if the voice has no channel (255).
 *
 * ROM: 0x800215A8 (180 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
u16 pp_inpGetMidiCtrl(u8 controller, u8 channel, u8 set);
u8 pp_inpTranslateExCtrl(u8 controller);

u16 pp_inpGetExCtrl(const VoiceState *voice, u8 controller);

u16 pp_inpGetExCtrl(const VoiceState *voice, u8 controller)
{
    u16 value;
    switch ((s32)(u8)pp_inpTranslateExCtrl(controller)) {
    case 160:
        value = (u16)(voice->lfo170 * 2 + 8192);
        break;
    case 161:
        value = (u16)(voice->lfo17C * 2 + 8192);
        break;
    default:
        value = (u16)(voice->channel != 255 ? (s32)(u16)pp_inpGetMidiCtrl(controller, voice->channel, voice->set) : 0);
        break;
    }
    return value;
}

PPRet pp_thunk_inpGetExCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_inpGetExCtrl((const VoiceState *)nat_ptr(a[0].v.i), (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetExCtrl = { "inpGetExCtrl", 0x800215A8u, "ii", 'i', 16, pp_thunk_inpGetExCtrl, 'g' };

/*
 * synth_fx_set_volume — MusyX: sets controller 7 (volume) to `value` on
 * every voice of a public sound id's chain. Returns 0 if any voice was
 * found, otherwise -1.
 *
 * ROM: 0x8001B7C0 (260 bytes)
 */
#include "pp_rt.h"

s32 pp_synth_fx_set_volume(u32 identifier, u8 value);

s32 pp_synth_fx_set_volume(u32 identifier, u8 value)
{
    {
        s32 result;
        u32 index;
        result = -1;
        identifier = (u32)(s32)pp_call_i(0x8001EDF4u, "i", "vidGetInternalId", 1, pp_ai(identifier));
        while (identifier != 4294967295u)
            {
                index = identifier & 255;
                if (pp_ld_u32(0x8004BEB8u + index * 416u + 96 /*VoiceState_80019C8C.identifier*/) == identifier)
                    {
                        result = 0;
                        if (pp_ld_u32(0x8004BEB8u + index * 416u + 36 /*VoiceState_80019C8C.flags*/) & 2)
                            {
                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(7), pp_ai((u8)index), pp_ai(pp_ld_u8(0x8004BEB8u + index * 416u + 85 /*VoiceState_80019C8C.channel55*/)), pp_ai(value));
                            }
                        else
                            {
                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(7), pp_ai((u8)index), pp_ai(pp_ld_u8(0x8004BEB8u + index * 416u + 75 /*VoiceState_80019C8C.set*/)), pp_ai(value));
                            }
                        identifier = pp_ld_u32(0x8004BEB8u + index * 416u + 16 /*VoiceState_80019C8C.child*/);
                    }
                else
                    {
                        return result;
                    }
            }
        return result;
    }
}

PPRet pp_thunk_synth_fx_set_volume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_synth_fx_set_volume(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_fx_set_volume = { "synth_fx_set_volume", 0x8001B7C0u, "ii", 'i', 32, pp_thunk_synth_fx_set_volume, 'g' };

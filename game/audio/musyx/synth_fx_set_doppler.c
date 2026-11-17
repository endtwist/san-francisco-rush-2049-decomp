/*
 * synth_fx_set_doppler — MusyX: sets the doppler value of a sound.
 *
 * Walks the voice chain of the public id and writes `value` as the 14-bit
 * controller pair 132/133 on each voice's controller row. Returns 0 if any
 * voice was found, otherwise -1.
 *
 * ROM: 0x8001B4A4 (336 bytes)
 */
#include "pp_rt.h"

s32 pp_synth_fx_set_doppler(u32 identifier, u16 value);

s32 pp_synth_fx_set_doppler(u32 identifier, u16 value)
{
    {
        s32 result;
        u32 index;
        u8 slot;
        u8 low;
        result = -1;
        identifier = pp_call_i(0x8001EDF4u, "i", "vidGetInternalId", 1, pp_ai(identifier));
        while (identifier != 4294967295u)
            {
                index = identifier & 255;
                if (pp_ld_u32(0x8004BEB8u + index * 416u + 96 /*VoiceState.identifier60*/) == identifier)
                    {
                        result = 0;
                        low = (u8)(value & 127);
                        if (pp_ld_u32(0x8004BEB8u + index * 416u + 36 /*VoiceState.flags24*/) & 2)
                            {
                                slot = (u8)index;
                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(132), pp_ai(slot), pp_ai(pp_ld_u8(0x8004BEB8u + index * 416u + 85 /*VoiceState.channel55*/)), pp_ai((u8)(value >> 7)));
                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(133), pp_ai(slot), pp_ai(pp_ld_u8(0x8004BEB8u + index * 416u + 85 /*VoiceState.channel55*/)), pp_ai(low));
                            }
                        else
                            {
                                slot = (u8)index;
                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(132), pp_ai(slot), pp_ai(pp_ld_u8(0x8004BEB8u + index * 416u + 75 /*VoiceState.channel4B*/)), pp_ai((u8)(value >> 7)));
                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(133), pp_ai(slot), pp_ai(pp_ld_u8(0x8004BEB8u + index * 416u + 75 /*VoiceState.channel4B*/)), pp_ai(low));
                            }
                        identifier = pp_ld_u32(0x8004BEB8u + index * 416u + 16 /*VoiceState.next10*/);
                    }
                else
                    {
                        return result;
                    }
            }
        return result;
    }
}

PPRet pp_thunk_synth_fx_set_doppler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_synth_fx_set_doppler(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_fx_set_doppler = { "synth_fx_set_doppler", 0x8001B4A4u, "ii", 'i', 32, pp_thunk_synth_fx_set_doppler, 'g' };

/*
 * synth_legato_try — MusyX synth: if the MIDI channel is in legato
 * (portamento) mode, re-keys its voices with synth_legato_retrigger() and
 * returns the voice id; otherwise, or if none was found, returns 0xFFFFFFFF.
 *
 * ROM: 0x80019ED0 (120 bytes)
 */
#include "pp_rt.h"

u32 pp_synth_legato_try(u8 key, u8 channel, u8 set);

u32 pp_synth_legato_try(u8 key, u8 channel, u8 set)
{
    {
        u32 identifier;
        if (channel != 255 && (u8)pp_call_i(0x80021028u, "ii", "synth_porta_flag_get", 2, pp_ai(channel), pp_ai(set)) != 0)
            {
                key = (u8)(key & 127);
                identifier = pp_call_i(0x80019C8Cu, "iii", "synth_legato_retrigger", 3, pp_ai(key), pp_ai(channel), pp_ai(set));
                if (identifier != 4294967295u)
                    {
                        return identifier;
                    }
            }
        return 4294967295u;
    }
}

PPRet pp_thunk_synth_legato_try(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_legato_try((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_legato_try = { "synth_legato_try", 0x80019ED0u, "iii", 'i', 32, pp_thunk_synth_legato_try, 'g' };

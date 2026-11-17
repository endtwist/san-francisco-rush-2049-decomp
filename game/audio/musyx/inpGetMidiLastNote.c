/*
 * inpGetMidiLastNote — MusyX input layer: returns the last note played on
 * (channel, set), from 0x80050C60 + set * 16 + channel, or from 0x80050CE0 +
 * channel when set is 255.
 *
 * ROM: 0x80020F98 (68 bytes)
 */
#include "pp_rt.h"

u8 pp_inpGetMidiLastNote(u8 channel, u8 set);

u8 pp_inpGetMidiLastNote(u8 channel, u8 set)
{
    {
        if (set != 255)
            {
                return pp_ld_u8(0x80050C60u + set * 16u + channel * 1u);
            }
        else
            {
                return pp_ld_u8(0x80050CE0u + channel * 1u);
            }
    }
}

PPRet pp_thunk_inpGetMidiLastNote(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetMidiLastNote((u8)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetMidiLastNote = { "inpGetMidiLastNote", 0x80020F98u, "ii", 'i', 8, pp_thunk_inpGetMidiLastNote, 'g' };

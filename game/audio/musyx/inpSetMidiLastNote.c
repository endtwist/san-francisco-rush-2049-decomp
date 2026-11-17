/*
 * inpSetMidiLastNote — MusyX input layer: stores the last note for (channel,
 * set) at 0x80050C60 + set * 16 + channel, or at 0x80050CE0 + channel when
 * set is 255.
 *
 * ROM: 0x80020F4C (76 bytes)
 */
#include "pp_rt.h"

void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value);

void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value)
{
    {
        if (set != 255)
            {
                pp_st_u8(0x80050C60u + set * 16u + channel * 1u, value);
            }
        else
            {
                pp_st_u8(0x80050CE0u + channel * 1u, value);
            }
    }
}

PPRet pp_thunk_inpSetMidiLastNote(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpSetMidiLastNote((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_inpSetMidiLastNote = { "inpSetMidiLastNote", 0x80020F4Cu, "iii", 'v', 32, pp_thunk_inpSetMidiLastNote, 'g' };

/*
 * inpSetMidiCtrl — MusyX input layer: stores a 7-bit controller value (value
 * & 127) for (controller, channel, set); set 255 selects the per-voice FX
 * table at 0x80055000, anything else the table at 0x80050D00.
 *
 * ROM: 0x80020610 (156 bytes)
 */
#include "pp_rt.h"

void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);

void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value)
{
    {
        if (set != 255)
            {
                pp_st_u8(0x80050D00u + set * 2144u + channel * 134u + controller * 1u, (u8)(value & 127));
            }
        else
            {
                pp_st_u8(0x80055000u + channel * 134u + controller * 1u, (u8)(value & 127));
            }
    }
}

PPRet pp_thunk_inpSetMidiCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpSetMidiCtrl((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_inpSetMidiCtrl = { "inpSetMidiCtrl", 0x80020610u, "iiii", 'v', 32, pp_thunk_inpSetMidiCtrl, 'g' };

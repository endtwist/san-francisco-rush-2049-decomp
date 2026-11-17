/*
 * inpSetMidiCtrl14 — MusyX input layer: stores a 14-bit controller value.
 *
 * For controllers below 64 and the pairs 128/129 and 132/133 the value is
 * split into an MSB (value >> 7) and an LSB (value & 127) stored in the
 * pair's two bytes; any other controller stores value >> 7 only.
 *
 * ROM: 0x800206AC (372 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_inpSetMidiCtrl14(u8 controller, u8 channel, u8 set, u16 value);

void pp_inpSetMidiCtrl14(u8 controller, u8 channel, u8 set, u16 value)
{
    {
        if (controller < 64)
            {
                inpSetMidiCtrl((u8)(controller & 31), channel, set, (u8)(value >> 7));
                inpSetMidiCtrl((u8)((controller & 31) + 32), channel, set, (u8)(value & 127));
            }
        else
            if (controller == 128 || controller == 129)
                {
                    inpSetMidiCtrl((u8)(controller & 254), channel, set, (u8)(value >> 7));
                    inpSetMidiCtrl((u8)((controller & 254) + 1), channel, set, (u8)(value & 127));
                }
            else
                if (controller == 132 || controller == 133)
                    {
                        inpSetMidiCtrl((u8)(controller & 254), channel, set, (u8)(value >> 7));
                        inpSetMidiCtrl((u8)((controller & 254) + 1), channel, set, (u8)(value & 127));
                    }
                else
                    {
                        inpSetMidiCtrl(controller, channel, set, (u8)(value >> 7));
                    }
    }
}

PPRet pp_thunk_inpSetMidiCtrl14(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpSetMidiCtrl14((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (u16)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_inpSetMidiCtrl14 = { "inpSetMidiCtrl14", 0x800206ACu, "iiii", 'v', 32, pp_thunk_inpSetMidiCtrl14, 'g' };

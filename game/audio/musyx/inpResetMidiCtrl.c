/*
 * inpResetMidiCtrl — MusyX input layer: resets a channel's controllers.
 *
 * Zeroes the channel's 134 controller bytes (in set `set`, or the per-voice
 * FX table for set 255), then sets the defaults: volume (7) 127, pan (10)
 * 64, pitch wheel (128) 64, doppler (132) 64 and the rest of the used
 * controllers 0. The last note is set to 255 and the portamento flag
 * cleared.
 *
 * ROM: 0x80020820 (484 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_inpResetMidiCtrl(u8 channel, u8 set);

void pp_inpResetMidiCtrl(u8 channel, u8 set)
{
    {
        u32 i;
        if (set != 255)
            {
                for (i = 0; i < 134; i++)
                    {
                        pp_st_u8(0x80050D00u + set * 2144u + channel * 134u + i * 1u, 0);
                    }
            }
        else
            {
                for (i = 0; i < 134; i++)
                    {
                        pp_st_u8(0x80055000u + channel * 134u + i * 1u, 0);
                    }
            }
        inpSetMidiCtrl(7, channel, set, 127);
        inpSetMidiCtrl(10, channel, set, 64);
        inpSetMidiCtrl(128, channel, set, 64);
        inpSetMidiCtrl(129, channel, set, 0);
        inpSetMidiCtrl(64, channel, set, 0);
        inpSetMidiCtrl(65, channel, set, 0);
        inpSetMidiCtrl(91, channel, set, 0);
        inpSetMidiCtrl(131, channel, set, 0);
        inpSetMidiCtrl(132, channel, set, 64);
        inpSetMidiCtrl(133, channel, set, 0);
        inpSetMidiLastNote(channel, set, 255);
        synth_porta_flag_set(channel, set, 0);
    }
}

PPRet pp_thunk_inpResetMidiCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpResetMidiCtrl((u8)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_inpResetMidiCtrl = { "inpResetMidiCtrl", 0x80020820u, "ii", 'v', 32, pp_thunk_inpResetMidiCtrl, 'g' };

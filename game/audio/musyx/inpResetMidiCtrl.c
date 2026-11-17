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
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(7), pp_ai(channel), pp_ai(set), pp_ai(127));
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(10), pp_ai(channel), pp_ai(set), pp_ai(64));
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(128), pp_ai(channel), pp_ai(set), pp_ai(64));
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(129), pp_ai(channel), pp_ai(set), pp_ai(0));
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(64), pp_ai(channel), pp_ai(set), pp_ai(0));
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(65), pp_ai(channel), pp_ai(set), pp_ai(0));
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(91), pp_ai(channel), pp_ai(set), pp_ai(0));
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(131), pp_ai(channel), pp_ai(set), pp_ai(0));
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(132), pp_ai(channel), pp_ai(set), pp_ai(64));
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(133), pp_ai(channel), pp_ai(set), pp_ai(0));
        pp_call_v(0x80020F4Cu, "iii", "inpSetMidiLastNote", 3, pp_ai(channel), pp_ai(set), pp_ai(255));
        pp_call_v(0x80020FDCu, "iii", "synth_porta_flag_set", 3, pp_ai(channel), pp_ai(set), pp_ai(0));
    }
}

PPRet pp_thunk_inpResetMidiCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpResetMidiCtrl((u8)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_inpResetMidiCtrl = { "inpResetMidiCtrl", 0x80020820u, "ii", 'v', 32, pp_thunk_inpResetMidiCtrl, 'g' };

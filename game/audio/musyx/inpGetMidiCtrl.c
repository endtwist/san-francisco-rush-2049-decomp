/*
 * inpGetMidiCtrl — MusyX input layer: reads a controller as a 14-bit value.
 *
 * Controllers live in 134-byte rows per channel: set `set` at 0x80050D00 +
 * set * 2144, or, for set 255, the per-voice FX table at 0x80055000.
 * Controllers below 64 and the pairs 128/129 and 132/133 combine an MSB and
 * LSB byte (MSB << 7 | LSB); 64 to 69 are switches reading 0 or 0x3FFF; 96
 * to 101 always read 0; the rest are the 7-bit value shifted left by 7.
 *
 * ROM: 0x80020A04 (932 bytes)
 */
#include "pp_rt.h"

u16 pp_inpGetMidiCtrl(u8 controller, u8 channel, u8 set);

u16 pp_inpGetMidiCtrl(u8 controller, u8 channel, u8 set)
{
    {
        u32 pair;
        if (set != 255)
            {
                if (controller < 64)
                    {
                        pair = 0x80050D00u + set * 2144u + channel * 134u + (u32)(controller & 31) * 1u;
                        return (u16)((pp_ld_u8(pair + 0 * 1u) << 7) | pp_ld_u8(pair + 32 * 1u));
                    }
                else
                    if (controller == 128 || controller == 129)
                        {
                            pair = 0x80050D00u + set * 2144u + channel * 134u + (u32)(controller & 254) * 1u;
                            return (u16)((pp_ld_u8(pair + 0 * 1u) << 7) | pp_ld_u8(pair + 1 * 1u));
                        }
                    else
                        if (controller == 132 || controller == 133)
                            {
                                pair = 0x80050D00u + set * 2144u + channel * 134u + (u32)(controller & 254) * 1u;
                                return (u16)((pp_ld_u8(pair + 0 * 1u) << 7) | pp_ld_u8(pair + 1 * 1u));
                            }
                        else
                            if (controller < 70)
                                {
                                    return (u16)(pp_ld_u8(0x80050D00u + set * 2144u + channel * 134u + controller * 1u) < 64 ? 0 : 16383);
                                }
                            else
                                if (controller >= 96 && controller <= 101)
                                    {
                                        return 0;
                                    }
                                else
                                    {
                                        return (u16)(pp_ld_u8(0x80050D00u + set * 2144u + channel * 134u + controller * 1u) << 7);
                                    }
            }
        else
            {
                if (controller < 64)
                    {
                        pair = 0x80055000u + channel * 134u + (u32)(controller & 31) * 1u;
                        return (u16)((pp_ld_u8(pair + 0 * 1u) << 7) | pp_ld_u8(pair + 32 * 1u));
                    }
                else
                    if (controller == 128 || controller == 129)
                        {
                            pair = 0x80055000u + channel * 134u + (u32)(controller & 254) * 1u;
                            return (u16)((pp_ld_u8(pair + 0 * 1u) << 7) | pp_ld_u8(pair + 1 * 1u));
                        }
                    else
                        if (controller == 132 || controller == 133)
                            {
                                pair = 0x80055000u + channel * 134u + (u32)(controller & 254) * 1u;
                                return (u16)((pp_ld_u8(pair + 0 * 1u) << 7) | pp_ld_u8(pair + 1 * 1u));
                            }
                        else
                            if (controller < 70)
                                {
                                    return (u16)(pp_ld_u8(0x80055000u + channel * 134u + controller * 1u) < 64 ? 0 : 16383);
                                }
                            else
                                if (controller >= 96 && controller <= 101)
                                    {
                                        return 0;
                                    }
                                else
                                    {
                                        return (u16)(pp_ld_u8(0x80055000u + channel * 134u + controller * 1u) << 7);
                                    }
            }
    }
}

PPRet pp_thunk_inpGetMidiCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetMidiCtrl((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetMidiCtrl = { "inpGetMidiCtrl", 0x80020A04u, "iii", 'i', 16, pp_thunk_inpGetMidiCtrl, 'g' };

/*
 * controller_poll — takes the game-side snapshot of the pad state and generates button auto-repeat.
 *
 * Takes the input mutex (queue 0x801497A8). Refreshes the last-input tick (0x80111958) when requested. Clears the ANY words
 * (0x80156944 held, 0x8015694C pressed, 0x80149784 repeat). While the suppress counter (u8 0x80111960) is nonzero it counts
 * down and zeroes all game-side pad words and sticks. Otherwise, per port: scales the raw stick bytes (0x80149B50) by the
 * calibration range (0x80149AF8) into 0x80156958, copies the held word (0x80149B30) to 0x80156978 and the press latch
 * (0x80149B10) to 0x80156998 and clears the latch, then for each button bit but START sets a repeat pulse (0x80143A00) when the
 * bit is first held or has been held for 0.2 s (0x80123F94) since its last pulse. Ports enabled by 0x80149B64 are ORed into
 * the ANY words.
 *
 * ROM: 0x800C95DC (928 bytes)
 */
#include "pp_rt.h"

void pp_controller_poll(void);
static f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw);

void pp_controller_poll(void)
{
    {
        s32 i;
        s32 b;
        s32 held;
        u32 mask;
        s32 connected;
        f32 repeat;
        f32 x;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801497A8u), pp_ai(0), pp_ai(1));
        if (pp_ld_s8(0x8011195Cu) != 0)
            {
                pp_st_s8(0x8011195Cu, 0);
                pp_st_s32(0x80111958u, pp_ld_s32(0x8002EB64u));
            }
        pp_st_s32(0x80156944u, 0);
        pp_st_s32(0x80149784u, 0);
        pp_st_s32(0x8015694Cu, 0);
        if (pp_ld_u8(0x80111960u) != 0)
            {
                pp_st_u8(0x80111960u, (u8)(pp_ld_u8(0x80111960u) - 1));
                for (i = 0; i < 4; i++)
                    {
                        pp_st_s32(0x80149B10u + (u32)i * 4u, 0);
                        pp_st_f32(0x80156958u + (u32)i * 8u + 4 /*.unk4*/, 0.0f);
                        pp_st_f32(0x80156958u + (u32)i * 8u + 0 /*.unk0*/, 0.0f);
                        pp_st_s32(0x80143A00u + (u32)i * 4u, 0);
                        pp_st_s32(0x80156978u + (u32)i * 4u, 0);
                        pp_st_s32(0x80156998u + (u32)i * 4u, 0);
                    }
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497A8u), pp_ai(0), pp_ai(0));
                return;
            }
        repeat = pp_ld_f32(0x80123F94u);
        for (i = 0; i < 4; i++)
            {
                x = pp_pad_stick_scale(1.0f, (f32)pp_ld_s8(0x80149AF8u + (u32)i * 2u + 0 * 1u), pp_ld_s8(0x80149B50u + (u32)i * 2u + 0 * 1u));
                pp_st_f32(0x80156958u + (u32)i * 8u + 4 /*.unk4*/, pp_pad_stick_scale(1.0f, (f32)pp_ld_s8(0x80149AF8u + (u32)i * 2u + 1 * 1u), pp_ld_s8(0x80149B50u + (u32)i * 2u + 1 * 1u)));
                pp_st_f32(0x80156958u + (u32)i * 8u + 0 /*.unk0*/, x);
                pp_st_s32(0x80156978u + (u32)i * 4u, pp_ld_s32(0x80149B30u + (u32)i * 4u));
                held = pp_ld_s32(0x80156978u + (u32)i * 4u);
                pp_st_s32(0x80156998u + (u32)i * 4u, pp_ld_s32(0x80149B10u + (u32)i * 4u));
                pp_st_s32(0x80149B10u + (u32)i * 4u, 0);
                pp_st_s32(0x80143A00u + (u32)i * 4u, 0);
                if (held != 0)
                    {
                        pp_st_s32(0x80111958u, pp_ld_s32(0x8002EB64u));
                    }
                connected = pp_ld_s8(0x80149B64u + (u32)i * 1u);
                if (connected)
                    {
                        pp_st_s32(0x8015694Cu, pp_ld_s32(0x8015694Cu) | pp_ld_s32(0x80156998u + (u32)i * 4u));
                        pp_st_s32(0x80156944u, pp_ld_s32(0x80156944u) | held);
                    }
                for (b = 0; b < 32; b++)
                    {
                        if (b != 0)
                            {
                                mask = (u32)(1 << b);
                                if ((u32)held & mask)
                                    {
                                        if (pp_ld_u32(0x80149B90u + (u32)i * 128u + (u32)b * 4u) == 0 || (u32)pp_f2i_s32(repeat * pp_ld_f32(0x8002AFB4u)) < (u32)pp_ld_s32(0x8002EB64u) - pp_ld_u32(0x80149B90u + (u32)i * 128u + (u32)b * 4u))
                                            {
                                                pp_st_s32(0x80143A00u + (u32)i * 4u, (s32)((u32)pp_ld_s32(0x80143A00u + (u32)i * 4u) | mask));
                                                pp_st_u32(0x80149B90u + (u32)i * 128u + (u32)b * 4u, (u32)pp_ld_s32(0x8002EB64u));
                                            }
                                    }
                                else
                                    {
                                        pp_st_u32(0x80149B90u + (u32)i * 128u + (u32)b * 4u, 0);
                                    }
                            }
                    }
                if (connected)
                    {
                        pp_st_s32(0x80149784u, pp_ld_s32(0x80149784u) | pp_ld_s32(0x80143A00u + (u32)i * 4u));
                    }
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497A8u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_controller_poll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_poll();
    return r;
}
const PPPortInfo pp_info_controller_poll = { "controller_poll", 0x800C95DCu, "", 'v', 32, pp_thunk_controller_poll, 'g' };

static
f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw)
{
    {
        f32 v;
        v = ((f32)raw * range) / calib;
        if (v < -range)
            {
                v = -range;
            }
        else
            if (range < v)
                {
                    v = range;
                }
        return v;
    }
}

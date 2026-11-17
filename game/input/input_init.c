/*
 * input_init — first-call initialisation of the controller path, then the first poll.
 *
 * On the first call (0x80111954 is 0) it sets the player state and mode of all players to 1, sets the stick calibration
 * ranges (0x80149AF8, 8 bytes) to 70, and creates the input mutex (queue 0x801497A8). It waits while the osContInit bit
 * pattern byte (0x80111950) is 0x80 (a byte compare), then runs controller_poll. The file carries static copies of
 * controller_poll and pad_stick_scale.
 *
 * ROM: 0x800E7038 (252 bytes)
 */
#include "pp_rt.h"

static void pp_controller_poll(void);
static f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw);
void pp_input_init(void);
static void pp_player_mode_set(s32 player, s32 value);
static void pp_player_state_set(s32 player, s32 value);

static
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

void pp_input_init(void)
{
    {
        if (pp_ld_s8(0x80111954u) == 0)
            {
                pp_player_state_set(-1, 1);
                pp_player_mode_set(-1, 1);
            }
        pp_st_s8(0x80111954u, 1);
        pp_st_s8(0x80149AFEu, 70);
        pp_st_s8(0x80149AFFu, 70);
        pp_st_s8(0x80149AFCu, 70);
        pp_st_s8(0x80149AFDu, 70);
        pp_st_s8(0x80149AFAu, 70);
        pp_st_s8(0x80149AFBu, 70);
        pp_st_s8(0x80149AF8u, 70);
        if (pp_ld_s8(0x80111968u) == 0)
            {
                pp_st_s8(0x80149AF9u, 70);
                pp_st_s8(0x80111968u, 1);
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x801497A8u), pp_ai(0x80152730u), pp_ai(1));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497A8u), pp_ai(0), pp_ai(0));
            }
        if (pp_ld_u8(0x80111950u) == 128)
            {
                do
                    {
                        pp_spin();   /* ROM: lbu t9 / beql t9,v0,self, ended by another thread (pp_spin_hook) */
                    }
                while (pp_ld_u8(0x80111950u) == 128);
            }
        pp_controller_poll();
    }
}

PPRet pp_thunk_input_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_input_init();
    return r;
}
const PPPortInfo pp_info_input_init = { "input_init", 0x800E7038u, "", 'v', 32, pp_thunk_input_init, 'g' };

static
void pp_player_mode_set(s32 player, s32 value)
{
    {
        s32 i;
        if (player == -1)
            {
                for (i = 0; i < 4; i++)
                    {
                        pp_st_s8(0x80149B74u + (u32)i * 1u, (s8)value);
                    }
            }
        else
            if (player < 4)
                {
                    pp_st_s8(0x80149B74u + (u32)player * 1u, (s8)value);
                }
    }
}

static
void pp_player_state_set(s32 player, s32 value)
{
    {
        s32 i;
        if (player == -1)
            {
                for (i = 0; i < 4; i++)
                    {
                        pp_st_s8(0x80149B64u + (u32)i * 1u, (s8)value);
                    }
            }
        else
            if (player < 4)
                {
                    pp_st_s8(0x80149B64u + (u32)player * 1u, (s8)value);
                }
    }
}

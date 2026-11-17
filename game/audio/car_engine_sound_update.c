/*
 * car_engine_sound_update — sets volume and pitch of a car's engine sound
 * layers from its engine speed and load.
 *
 * Does nothing while the sound flag 0x8010FFC0 is clear. rpm is the absolute
 * value of the car's engine speed (+2000), floored at 890 when bit 0x400000 of
 * 0x801174B4 is clear and the car's sound mode (+1996) is not 2; load is the
 * float at +1028. Each of the two engine layers of the car's sound set
 * (0x80140420 + slot*84) gets a volume (from the ratio of two rpm references,
 * clamped to 0..2) and a pitch interpolated over three rpm breakpoints and
 * scaled by the load. Mode 2 cars scale the pitch by 0.8 - 0.05 per player and
 * send a changed value to the layer's sound handle. Other cars scale it by 0.75
 * and update their positioned voices with voice_position_set; there, when the
 * halfword at 0x80152032 is nonzero, a random extra voice (sound 98..100, one
 * try in five) starts on the fourth record while it is not playing, and with
 * bit 0x400000 set that record is released instead. Returns early if a layer
 * has no handle.
 *
 * ROM: 0x800E0050 (1440 bytes)
 */
#include "pp_rt.h"

static void pp_eng_volume(s32 h, f32 value);
void pp_car_engine_sound_update(u32 m);

static
void pp_eng_volume(s32 h, f32 value)
{
    {
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        pp_call_v(0x80091CA4u, "iffff", "snd_params_set", 5, pp_ai((u32)h), pp_af(-2.0f), pp_af(-2.0f), pp_af(-2.0f), pp_af(value));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    }
}

void pp_car_engine_sound_update(u32 m)
{
    PP_FRAME(_fp, 8);
    {
        f32 rpm;
        f32 load;
        s32 slot;
        s32 i;
        u32 set;
        u32 t;
        f32 vol;
        f32 pitch;
        f32 k;
        u32 pos;
        u32 ref;
        slot = pp_ld_s16(m + 1990 /*.slot*/);
        if (pp_ld_s8(0x8010FFC0u) == 0)
            {
                return;
            }
        if (pp_ld_s16(m + 2000 /*.rpm*/) < 0)
            {
                rpm = (f32)-pp_ld_s16(m + 2000 /*.rpm*/);
            }
        else
            {
                rpm = (f32)pp_ld_s16(m + 2000 /*.rpm*/);
            }
        load = pp_ld_f32(m + 1028 /*.f404*/);
        if (!(pp_ld_u32(0x801174B4u) & 4194304) && pp_ld_s8(m + 1996 /*.unk7CC*/) != 2 && !(rpm < 8.9e2f))
            {
                rpm = 8.9e2f;
            }
        set = 0x80140420u + (u32)slot * 84u;
        ref = 0x801141B0u;
        for (i = 0; i < 2; i++)
            {
                if (pp_ld_s32(set + 4 /*.rec*/ + (u32)i * 20u + 0 /*.handle*/) == -1)
                    {
                        return;
                    }
                t = pp_ld_u32(set + 0 /*.tbl*/) + (u32)i * 32u;
                vol = ((f32)pp_ld_u16(t + 4 /*.r0*/) / (f32)pp_ld_u16(t + 6 /*.r1*/)) * (rpm / (f32)(s32)pp_ld_u16(t + 4 /*.r0*/) - 1.0f) + 1.0f;
                vol = vol < 0.0f ? 0.0f : (vol > 2.0f ? 2.0f : vol);
                if (rpm < (f32)(s32)pp_ld_u16(t + 8 /*.b0*/))
                    {
                        pitch = pp_ld_f32(t + 16 /*.p0*/);
                    }
                else
                    if (rpm < (f32)(s32)pp_ld_u16(t + 10 /*.b1*/))
                        {
                            pitch = (rpm - (f32)(s32)pp_ld_u16(t + 8 /*.b0*/)) / (f32)(pp_ld_u16(t + 10 /*.b1*/) - pp_ld_u16(t + 8 /*.b0*/));
                            pitch = (pp_ld_f32(t + 20 /*.p1*/) - pp_ld_f32(t + 16 /*.p0*/)) * pitch + pp_ld_f32(t + 16 /*.p0*/);
                        }
                    else
                        if (rpm < (f32)(s32)pp_ld_u16(t + 12 /*.b2*/))
                            {
                                pitch = (rpm - (f32)(s32)pp_ld_u16(t + 10 /*.b1*/)) / (f32)(pp_ld_u16(t + 12 /*.b2*/) - pp_ld_u16(t + 10 /*.b1*/));
                                pitch = (pp_ld_f32(t + 24 /*.p2*/) - pp_ld_f32(t + 20 /*.p1*/)) * pitch + pp_ld_f32(t + 20 /*.p1*/);
                            }
                        else
                            {
                                pitch = pp_ld_f32(t + 24 /*.p2*/);
                            }
                pitch = pitch * (0.85f + ((load + 2.0e2f) / 9.0e2f) * 0.15f);
                if (pp_ld_s8(m + 1996 /*.unk7CC*/) == 2)
                    {
                        pitch = pitch * (0.8f - 0.05f * (f32)(pp_ld_s32(0x8014A110u) == 2 ? 1 : (s32)pp_ld_s16(0x8014A108u)));
                        if (vol != pp_ld_f32(set + 4 /*.rec*/ + (u32)i * 20u + 4 /*.unk4*/ + 1 * 4u))
                            {
                                pp_st_f32(set + 4 /*.rec*/ + (u32)i * 20u + 4 /*.unk4*/ + 1 * 4u, vol);
                                pp_eng_volume(pp_ld_s32(set + 4 /*.rec*/ + (u32)i * 20u + 0 /*.handle*/), vol);
                            }
                        if (pitch != pp_ld_f32(set + 4 /*.rec*/ + (u32)i * 20u + 4 /*.unk4*/ + 0 * 4u))
                            {
                                pp_st_f32(set + 4 /*.rec*/ + (u32)i * 20u + 4 /*.unk4*/ + 0 * 4u, pitch);
                                pp_call_v(0x80091E5Cu, "if", "snd_volume_set", 2, pp_ai((u32)pp_ld_s32(set + 4 /*.rec*/ + (u32)i * 20u + 0 /*.handle*/)), pp_af(pitch));
                            }
                    }
                else
                    {
                        pitch = pitch * 0.75f;
                        pos = m + 556 /*.pos*/;
                        if (pp_ld_u32(0x801174B4u) & 4194304)
                            {
                                if (pp_ld_s32(set + 4 /*.rec*/ + 3 * 20u + 0 /*.handle*/) != -1)
                                    {
                                        pp_call_v(0x800D54E0u, "ii", "player_conditional_check", 2, pp_ai(set + 4 /*.rec*/ + 3 * 20u), pp_ai(1));
                                    }
                            }
                        else
                            if (0.75f < (f32)(s32)pp_ld_s16(0x80152032u))
                                {
                                    if (pp_ld_s32(set + 4 /*.rec*/ + 3 * 20u + 0 /*.handle*/) == -1 || (s32)pp_call_i(0x800BF148u, "i", "voice_is_playing", 1, pp_ai((u32)pp_ld_s32(set + 4 /*.rec*/ + 3 * 20u + 0 /*.handle*/))) == 0)
                                        {
                                            if (pp_f2i_s32(pp_call_f(0x8008B2E4u, "f", "rand_float_max", 1, pp_af(5.0f))) == 0)
                                                {
                                                    pp_st_s32(set + 4 /*.rec*/ + 3 * 20u + 0 /*.handle*/, (s32)pp_call_i(0x800AED64u, "iiffffiiii", "voice_play_3d", 10, pp_ai(ref), pp_ai((u32)(s32)ref), pp_af(4.0e2f), pp_af(0.0f), pp_af(1.0f), pp_af(0.0f), pp_ai((u32)pp_f2i_s32(pp_call_f(0x8008B2E4u, "f", "rand_float_max", 1, pp_af(3.0f)) + 98.0f)), pp_ai((u32)slot), pp_ai(0), pp_ai(128)));
                                                    pp_call_v(0x800BF2B8u, "iiiff", "voice_position_set", 5, pp_ai((u32)pp_ld_s32(set + 4 /*.rec*/ + 3 * 20u + 0 /*.handle*/)), pp_ai((u32)(s32)pos), pp_ai((u32)(s32)ref), pp_af(0.8f), pp_af(-2.0f));
                                                }
                                        }
                                }
                        if (vol != pp_ld_f32(set + 4 /*.rec*/ + (u32)i * 20u + 4 /*.unk4*/ + 1 * 4u))
                            {
                                pp_st_f32(set + 4 /*.rec*/ + (u32)i * 20u + 4 /*.unk4*/ + 1 * 4u, vol);
                            }
                        else
                            {
                                vol = -2.0f;
                            }
                        pp_call_v(0x800BF2B8u, "iiiff", "voice_position_set", 5, pp_ai((u32)pp_ld_s32(set + 4 /*.rec*/ + (u32)i * 20u + 0 /*.handle*/)), pp_ai((u32)(s32)pos), pp_ai((u32)(s32)ref), pp_af(pitch), pp_af(vol));
                    }
            }
    }
}

PPRet pp_thunk_car_engine_sound_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_engine_sound_update(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_engine_sound_update = { "car_engine_sound_update", 0x800E0050u, "i", 'v', 32, pp_thunk_car_engine_sound_update, 'g' };

/*
 * sound_emitter_schedule — steps every sound emitter (a short chain of sounds).
 *
 * Walks the emitter list whose head is at 0x80149868 (next pointer at +0).
 * An emitter holds up to four sound ids (words at +28, -1 = unused), played one
 * after the other; the byte at +24 is the index of the next one, the handle of
 * the current sound is at +56, and +44, +48 and +52 are passed to snd_play as
 * other, value and mode.
 *
 * An emitter is released (its sound freed with snd_free, then entity_flag_check
 * called on the emitter) when its stop byte (+14) is set or, before its first
 * sound has started, when its time window (start +16, length +20, on the
 * 14400.0 sound clock 0x80152748) has passed. Otherwise, when its current sound
 * is gone or has ended (state 2, no pending commands, voice no longer active, in
 * which case audio_effect_setup frees the sound node), the next id that is not
 * -1 is started with snd_play and the emitter is stored in the new node's +64.
 * If no ids are left the emitter is released through entity_flag_check.
 *
 * ROM: 0x800988D8 (380 bytes)
 */
#include "pp_rt.h"

void pp_sound_emitter_schedule(void);

void pp_sound_emitter_schedule(void)
{
    {
        f32 temp_f0;
        f32 temp_f14;
        f32 var_f12;
        s32 temp_a0;
        s32 temp_s5;
        s32 temp_v0;
        s32 temp_v0_2;
        s32 var_s3;
        s32 var_v0;
        u8 temp_t7;
        u8 var_v0_2;
        var_s3 = pp_ld_s32(0x80149868u);
        if (var_s3 != 0)
            {
                do
                    {
                        temp_s5 = pp_ld_s32((u32)var_s3 + 0 * 1u);
                        if (pp_ld_s8((u32)var_s3 + 14 * 1u) == 0)
                            {
                                temp_a0 = pp_ld_s32((u32)var_s3 + 56 * 1u);
                                if (temp_a0 == -1)
                                    {
                                        temp_f0 = pp_ld_f32((u32)var_s3 + 16 * 1u);
                                        temp_f14 = temp_f0 + pp_ld_f32((u32)var_s3 + 20 * 1u);
                                        var_f12 = temp_f14;
                                        if (pp_ld_f32(0x80152748u) < temp_f0)
                                            {
                                                var_f12 = temp_f14 - 1.44e4f;
                                            }
                                        var_v0 = 0;
                                        if (var_f12 < pp_ld_f32(0x80152748u))
                                            {
                                                var_v0 = 1;
                                            }
                                        if (var_v0 != 0)
                                            {
                                                goto block_9;
                                            }
                                        goto block_10;
                                    }
block_10:
                                temp_v0 = (s32)pp_call_i(0x80091BA8u, "i", "snd_handle_lookup", 1, pp_ai((u32)temp_a0));
                                if (temp_v0 != 0)
                                    {
                                        if (pp_ld_s32((u32)temp_v0 + 16 * 1u) == 2 && pp_ld_u8((u32)temp_v0 + 26 * 1u) == 0 && (s32)pp_call_i(0x800987E8u, "i", "voice_is_active", 1, pp_ai((u32)pp_ld_s32((u32)temp_v0 + 60 * 1u))) == 0)
                                            {
                                                pp_call_v(0x80095800u, "i", "audio_effect_setup", 1, pp_ai((u32)temp_v0));
                                                goto block_15;
                                            }
                                    }
                                else
                                    {
block_15:
                                        var_v0_2 = pp_ld_u8((u32)var_s3 + 24 * 1u);
                                        if (pp_ld_s32((u32)(var_s3 + var_v0_2 * 4) + 28 * 1u) == -1)
                                            {
loop_16:
                                                temp_t7 = (u8)(var_v0_2 + 1);
                                                var_v0_2 = (u8)(temp_t7 & 255);
                                                pp_st_u8((u32)var_s3 + 24 * 1u, temp_t7);
                                                if (var_v0_2 < 4)
                                                    {
                                                        if (pp_ld_s32((u32)(var_s3 + var_v0_2 * 4) + 28 * 1u) == -1)
                                                            {
                                                                goto loop_16;
                                                            }
                                                    }
                                            }
                                        if (var_v0_2 >= 4)
                                            {
                                                pp_call_v(0x80098874u, "i", "entity_flag_check", 1, pp_ai((u32)var_s3));
                                            }
                                        else
                                            {
                                                pp_st_u8((u32)var_s3 + 24 * 1u, (u8)(var_v0_2 + 1));
                                                temp_v0_2 = (s32)pp_call_i(0x80092360u, "iiii", "snd_play", 4, pp_ai((u32)pp_ld_s32((u32)(var_s3 + var_v0_2 * 4) + 28 * 1u)), pp_ai((u32)pp_ld_s32((u32)var_s3 + 44 * 1u)), pp_ai((u32)pp_ld_s32((u32)var_s3 + 48 * 1u)), pp_ai(pp_ld_u8((u32)var_s3 + 52 * 1u)));
                                                pp_st_s32((u32)var_s3 + 56 * 1u, temp_v0_2);
                                                pp_st_s32((u32)(s32)pp_call_i(0x80091BA8u, "i", "snd_handle_lookup", 1, pp_ai((u32)temp_v0_2)) + 64 * 1u, var_s3);
                                            }
                                    }
                            }
                        else
                            {
block_9:
                                pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32((u32)var_s3 + 56 * 1u)));
                                pp_call_v(0x80098874u, "i", "entity_flag_check", 1, pp_ai((u32)var_s3));
                            }
                        var_s3 = temp_s5;
                    }
                while (temp_s5 != 0);
            }
    }
}

PPRet pp_thunk_sound_emitter_schedule(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_emitter_schedule();
    return r;
}
const PPPortInfo pp_info_sound_emitter_schedule = { "sound_emitter_schedule", 0x800988D8u, "", 'v', 32, pp_thunk_sound_emitter_schedule, 'g' };

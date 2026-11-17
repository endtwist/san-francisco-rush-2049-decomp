/*
 * speed_mode0_wrapper — calls snd_master_volume_queue with its last two arguments fixed.
 *
 * Calls snd_master_volume_queue(blend, amount, 1, 0), which queues a type-10 sound command
 * (blend clamped to 0..1, amount floored at 0) on the sound queue at
 * 0x801427A8 under the lock at 0x80142728. The file includes a private copy of
 * snd_master_volume_queue (0x800C9210).
 *
 * ROM: 0x800C92DC (88 bytes)
 */
#include "pp_rt.h"

static void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);
void pp_speed_mode0_wrapper(f32 blend, f32 amount);

static /* snd_master_volume_queue @ 0x800C9210 */
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second)
{
    {
        f32 var_f0;
        u32 temp_v0;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        temp_v0 = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
        pp_st_s8(temp_v0 + 2 * 1u, 10);
        if (blend < 0.0f)
            {
                pp_st_f32(temp_v0 + 4 * 1u, 0.0f);
            }
        else
            {
                if (blend > 1.0f)
                    {
                        var_f0 = 1.0f;
                    }
                else
                    {
                        var_f0 = blend;
                    }
                pp_st_f32(temp_v0 + 4 * 1u, var_f0);
            }
        if (amount < 0.0f)
            {
                pp_st_f32(temp_v0 + 8 * 1u, 0.0f);
            }
        else
            {
                pp_st_f32(temp_v0 + 8 * 1u, amount);
            }
        pp_st_s8(temp_v0 + 12 * 1u, (s8)first);
        pp_st_s8(temp_v0 + 13 * 1u, (s8)second);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(temp_v0), pp_ai(0));
    }
}

/* speed_mode0_wrapper @ 0x800C92DC */
void pp_speed_mode0_wrapper(f32 blend, f32 amount)
{
    {
        pp_snd_master_volume_queue(blend, amount, 1, 0);
    }
}

PPRet pp_thunk_speed_mode0_wrapper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_speed_mode0_wrapper(a[0].v.f, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_speed_mode0_wrapper = { "speed_mode0_wrapper", 0x800C92DCu, "ff", 'v', 32, pp_thunk_speed_mode0_wrapper, 'g' };

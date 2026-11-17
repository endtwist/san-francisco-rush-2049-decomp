/*
 * snd_master_volume_queue — queues a sound command that sets blend and amount.
 *
 * Takes the sound lock (0x80142728), allocates a type-10 sound command with blend
 * (clamped to 0 to 1) and amount (floored at 0) and the two small ids first and
 * second, and posts it to the sound queue at 0x801427A8. The race state's music
 * fade calls it with blend 0.0 and amount 3.0.
 *
 * ROM: 0x800C9210 (204 bytes)
 */
#include "pp_rt.h"

void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);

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

PPRet pp_thunk_snd_master_volume_queue(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_master_volume_queue(a[0].v.f, a[1].v.f, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_snd_master_volume_queue = { "snd_master_volume_queue", 0x800C9210u, "ffii", 'v', 32, pp_thunk_snd_master_volume_queue, 'g' };

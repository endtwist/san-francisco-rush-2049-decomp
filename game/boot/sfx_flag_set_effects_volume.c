/*
 * sfx_flag_set_effects_volume — sets a flag byte and sends a speed command to the sound command queue.
 *
 * Despite its name it does not wait for a retrace. It stores `flag` in the byte at
 * 0x8010FFC0 and calls snd_master_volume_queue with blend = 0 when the flag is set, otherwise the signed byte
 * at 0x80146115 divided by 10, the amount at 0x801247EC and the two flags 0 and 1. snd_master_volume_queue
 * (file-private copy, ROM 0x800C9210) takes the queue lock 0x80142728, allocates a sound
 * command, fills it as type 10 (blend clamped to 0..1, amount floored at 0, the two flag
 * bytes) and sends it to the command queue at 0x801427A8.
 *
 * ROM: 0x800FB234 (148 bytes)  sfx_flag_set_effects_volume
 * ROM: 0x800C9210  snd_master_volume_queue
 */
#include "pp_rt.h"

static void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);
void pp_sfx_flag_set_effects_volume(s32 flag);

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

/* sfx_flag_set_effects_volume @ 0x800FB234 */
void pp_sfx_flag_set_effects_volume(s32 flag)
{
    {
        f32 blend;
        pp_st_s8(0x8010FFC0u, (s8)flag);
        if (flag)
            blend = 0.0f;
        else
            blend = (f32)pp_ld_s8(0x80146115u) / 1.0e1f;
        pp_snd_master_volume_queue(blend, pp_ld_f32(0x801247ECu), 0, 1);
    }
}

PPRet pp_thunk_sfx_flag_set_effects_volume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sfx_flag_set_effects_volume((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sfx_flag_set_effects_volume = { "sfx_flag_set_effects_volume", 0x800FB234u, "i", 'v', 32, pp_thunk_sfx_flag_set_effects_volume, 'g' };

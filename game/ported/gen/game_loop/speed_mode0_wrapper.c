/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : speed_mode0_wrapper
 *   ROM addr : 0x800C92DC   size: 88 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/groups/codex_vsync_a145/group.c (byte-matched; lock src/blob/groups/codex_vsync_a145/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/speed_mode0_wrapper.c (see docs/058). */
#include "pp_rt.h"

static void pp_speed_set(f32 blend, f32 amount, s32 first, s32 second);
void pp_speed_mode0_wrapper(f32 blend, f32 amount);

static /* speed_set @ 0x800C9210: mechanically ported by port.py */
void pp_speed_set(f32 blend, f32 amount, s32 first, s32 second)
{
    {
        f32 var_f0;
        u32 temp_v0;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(1))));
        (temp_v0 = (u32)(pp_call_i(0x80091B00u, "", "func_80091B00", 0)));
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((2)) * 1u)))), ((s8)(10)));
        if ((blend < 0x0.0p+0f))
            {
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), 0x0.0p+0f);
            }
        else
            {
                if ((blend > 0x1.0000000000000p+0f))
                    {
                        (var_f0 = (f32)(0x1.0000000000000p+0f));
                    }
                else
                    {
                        (var_f0 = (f32)(blend));
                    }
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), var_f0);
            }
        if ((amount < 0x0.0p+0f))
            {
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((8)) * 1u)))), 0x0.0p+0f);
            }
        else
            {
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((8)) * 1u)))), ((f32)(amount)));
            }
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((12)) * 1u)))), ((s8)(first)));
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((13)) * 1u)))), ((s8)(second)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(temp_v0)), pp_ai((u32)(0))));
    }
}

/* speed_mode0_wrapper @ 0x800C92DC: mechanically ported by port.py */
void pp_speed_mode0_wrapper(f32 blend, f32 amount)
{
    {
        pp_speed_set(blend, amount, 1, 0);
    }
}

PPRet pp_thunk_speed_mode0_wrapper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_speed_mode0_wrapper((f32)a[0].v.f, (f32)a[1].v.f);
    return r;
}
const PPPortInfo pp_info_speed_mode0_wrapper = { "speed_mode0_wrapper", 0x800C92DCu, "ff", 'v', 32, pp_thunk_speed_mode0_wrapper, 'g' };

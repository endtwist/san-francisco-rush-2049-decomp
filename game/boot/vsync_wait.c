/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vsync_wait
 *   ROM addr : 0x800FB234   size: 148 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/groups/codex_vsync_a145/group.c (byte-matched; lock src/blob/groups/codex_vsync_a145/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/vsync_wait.c (see docs/058). */
#include "pp_rt.h"

static void pp_speed_set(f32 blend, f32 amount, s32 first, s32 second);
void pp_vsync_wait(s32 flag);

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

/* vsync_wait @ 0x800FB234: mechanically ported by port.py */
void pp_vsync_wait(s32 flag)
{
    {
        f32 blend;
        pp_st_s8(0x8010FFC0u, ((s8)(flag)));
        if (flag)
            (blend = (f32)(0x0.0p+0f));
        else
            (blend = (f32)((((f32)(pp_ld_s8(0x80146115u))) / 0x1.4000000000000p+3f)));
        pp_speed_set(blend, pp_ld_f32(0x801247ECu), 0, 1);
    }
}

PPRet pp_thunk_vsync_wait(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vsync_wait((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vsync_wait = { "vsync_wait", 0x800FB234u, "i", 'v', 32, pp_thunk_vsync_wait, 'g' };

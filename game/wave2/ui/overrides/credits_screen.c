/* gamecore/wave2/ui/overrides/credits_screen.c — HAND fix of the generated port (wave-2 ui).
 *   ROM addr : 0x800D6698   size: 296 bytes
 *   started from: gen/credits_screen.c (tools/port.py transform of cloud/work/near-miss/credits_screen/base.c)
 *   what was wrong: the source calls func_80091B00 (allocate a message slot: sets byte 3 of the first free
 *     24-byte slot at 0x80142DD8) a second time at the top of the `if (0x8011062C)` arm. The ROM calls it once
 *     (0x800D66B8); its arm starts at 0x800D6700 with the record loop. Evidence (lane F final, docs/116): designed
 *     lines with 0x8011062C = 1 (os=1) FAIL by 1-3 bytes at 0x80142DF0..F3 before the fix, PASS after.
 * validated by the oracle (gamecore/wave2/ui/test.sh). */
#include "pp_rt.h"

void pp_credits_screen(void);

/* credits_screen @ 0x800D6698: mechanically ported by port.py */
void pp_credits_screen(void)
{
    {
        u32 temp_v0;
        u32 var_s0;
        s32 temp_v0_2;
        s32 new_var;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)((0x80142728u))))), pp_ai((u32)(((u32)(((u32)(0)))))), pp_ai((u32)(1))));
        (temp_v0 = (u32)(pp_call_i(0x80091B00u, "", "func_80091B00", 0)));
        pp_st_s8((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(2) * 1u))))), ((s8)(1)));
        (temp_v0_2 = (s32)(0));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)((0x80142728u))))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)((0x801427A8u))))), pp_ai((u32)(((u32)(temp_v0)))), pp_ai((u32)(0))));
        if ((((s32)(pp_ld_s8(0x8011062Cu))) != temp_v0_2))
            {
                (var_s0 = (u32)(0x801102B4u));
                /* fixed: the near-miss source called func_80091B00 (message-slot allocator) a second time here;
                 * the ROM does not (0x800D66FC..0x800D6718: straight into the record loop) */
                (new_var = (s32)(0));
                do
                    {
                        (temp_v0_2 = (s32)(pp_ld_s32((((u32)((((u32)((((u32)(var_s0)))) + (u32)(4) * 1u))))))));
                        if ((temp_v0_2 != ((-1))))
                            {
                                pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(((s16)(temp_v0_2)))), pp_ai((u32)(new_var)), pp_ai((u32)(0)));
                                pp_st_s32((((u32)((((u32)((((u32)(var_s0)))) + (u32)(4) * 1u))))), (-1));
                            }
                        (var_s0 = (u32)(((u32)(var_s0) + (u32)(16) * 4u)));
                    }
                while ((var_s0 != (0x801105B4u)));
                pp_st_s32(0x801105B4u, new_var);
                (temp_v0_2++);
                (temp_v0_2--);
                if ((!((pp_ld_s32(0x801174B4u) & 2080636926))))
                    {
                        pp_call_v(0x800B45BCu, "i", "sound_handles_clear", 1, pp_ai((u32)(new_var)));
                        pp_st_s32(0x80110648u, new_var);
                    }
                ({ u32 _t1 = 0x8011062Cu; pp_st_s8(_t1, (s8)((s32)pp_ld_s8(_t1) + (s32)(new_var))); });
                if ((pp_ld_s32(0x80110630u) != new_var))
                    {
                        pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(pp_ld_s32(0x80110630u))));
                        pp_st_s32(0x80110630u, 0);
                    }
                pp_call_v(0x800B557Cu, "", "ambient_sounds_clear", 0);
                pp_st_s8(0x80110634u, ((s8)(new_var)));
                pp_st_s8(0x8011062Cu, ((s8)(0)));
            }
    }
}

PPRet pp_thunk_credits_screen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_credits_screen();
    return r;
}
const PPPortInfo pp_info_credits_screen = { "credits_screen", 0x800D6698u, "", 'v', 32, pp_thunk_credits_screen, 'o' };

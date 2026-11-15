/* wave-2 hand fix (gamecore/wave2/world/overrides) — forked from gen/func_801084D4.c.
 *   function : func_801084D4   ROM addr : 0x801084D4   size: 1500 bytes
 *   source   : cloud/work/ipa-groups/catchup_logic/cu.c (NOT byte-matched), one fix:
 *   reason   : per drawn player the ROM ends the 9-glyph time loop with func_800ED66C(-1.0f)
 *              (0x80108A18 lui at,0xBF80 / mtc1 at,f12 / jal 0x800ED66C), which stores -1.0 to
 *              0x80114748 and clears bit 0x20 of 0x80149B88 again after the fade call
 *              func_800ED66C((int)(t*255/3)) of the last 3 seconds. The candidate dropped that
 *              call, leaving the fade value set. Evidence: harvest misc (docs/080 sec. 6) real
 *              entry captures in circuit / ghost / race1p races with a fading time: REF keeps
 *              0x80114748 = -1.0 and 0x80149B8B = 0, the candidate 252.0 and 0x20
 *              (dumps/harvest10/misc/findings.txt). Only change: the added call.
 * Bar: behavioural identity with the ROM (gamecore/wave2/world/test.sh oracle). */
#include "pp_rt.h"

s32 pp_func_801084D4(s32 arg0);

/* func_801084D4 @ 0x801084D4: mechanically ported by port.py */
s32 pp_func_801084D4(s32 arg0)
{
    PP_FRAME(_fp, 16);
    {
        s32 d0_;
        s32 f0_;
        s32 f1_;
        s32 f2_;
        s32 f3_;
        s32 f4_;
        s32 f5_;
        s32 f6_;
        s32 f7_;
        s32 f8_;
        s32 f9_;
        s32 f10_;
        s32 j;
        s32 i;
        s32 ms;
        s32 w1;
        s32 w2;
        s32 x;
        s32 y;
        s32 px;
        s32 adv;
        s32 old;
        s32 s;
        f32 t;
        if ((((pp_ld_u32(0x801174B4u) & ((u32)(8)))) || (((s32)(pp_ld_s8(0x8015723Cu))) == 0)))
            {
                return 1;
            }
        pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(((f32)(0))));
        pp_st_s32((0x80118E20u + (u32)(1) * 4u), 3);
        pp_st_s32((0x80118E20u + (u32)(0) * 4u), 1);
        if ((((s32)(pp_ld_s16(0x80151AD0u))) == 1))
            {
                pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1)));
                (s = (s32)(((s32)(((s8)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(1))))))));
                pp_call_v(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0)));
            }
        else
            {
                pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1)));
                (s = (s32)(((s32)(((s8)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(2))))))));
                pp_call_v(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0)));
            }
        (w1 = (s32)((((s32)(((u8)pp_call_i(0x800BDDFCu, "i", "camera_shake_update", 1, pp_ai((u32)(56)))))) + 1)));
        (old = (s32)(((s32)(((s8)pp_call_i(0x800B41C0u, "i", "object_byte9_set", 1, pp_ai((u32)(((s8)(0))))))))));
        (w2 = (s32)((((s32)(((u8)pp_call_i(0x800BDDFCu, "i", "camera_shake_update", 1, pp_ai((u32)(58)))))) + 1)));
        ((s8)pp_call_i(0x800B41C0u, "i", "object_byte9_set", 1, pp_ai((u32)(((s8)(old))))));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x80151AD0u)))); (i++))
            {
                if ((pp_ld_s32(0x801170FCu) == 0))
                    {
                        ({ u32 _t1 = (0x80142740u + (u32)(i) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) - (f32)(pp_ld_f32(0x8002EB94u)))); });
                    }
                (t = (f32)(pp_ld_f32((0x80142740u + (u32)(i) * 4u))));
                if (((t <= 0x0.0p+0f) || (((s32)(pp_ld_s8(((0x80152818u + (u32)(i) * 952u) + 239 /*.state*/)))) == 1)))
                    {
                        pp_st_f32((0x80142740u + (u32)(i) * 4u), 0x0.0p+0f);
                        continue;
                    }
                (x = (s32)(pp_div_s32((((6 * w1) + (2 * w2))), 2)));
                (ms = (s32)(pp_f2i_s32(((pp_ld_f32((0x80142770u + (u32)(i) * 4u)) * 0x1.f400000000000p+9f)))));
                (ms = (s32)(((ms < 0) ? 0 : ms)));
                pp_st_u8(((_fp + 0) + (u32)(0) * 1u), ((u8)((pp_div_s32(ms, 600000) + 48))));
                pp_st_u8(((_fp + 0) + (u32)(1) * 1u), ((u8)((pp_rem_s32(pp_div_s32(ms, 60000), 10) + 48))));
                pp_st_u8(((_fp + 0) + (u32)(2) * 1u), ((u8)(58)));
                pp_st_u8(((_fp + 0) + (u32)(3) * 1u), ((u8)((pp_rem_s32(pp_div_s32(ms, 10000), 6) + 48))));
                pp_st_u8(((_fp + 0) + (u32)(4) * 1u), ((u8)((pp_rem_s32(pp_div_s32(ms, 1000), 10) + 48))));
                pp_st_u8(((_fp + 0) + (u32)(5) * 1u), ((u8)(46)));
                pp_st_u8(((_fp + 0) + (u32)(6) * 1u), ((u8)((pp_rem_s32(pp_div_s32(ms, 100), 10) + 48))));
                pp_st_u8(((_fp + 0) + (u32)(7) * 1u), ((u8)((pp_rem_s32(pp_div_s32(ms, 10), 10) + 48))));
                pp_st_u8(((_fp + 0) + (u32)(8) * 1u), ((u8)((pp_rem_s32(ms, 10) + 48))));
                pp_st_u8(((_fp + 12) + (u32)(1) * 1u), ((u8)(0)));
                if ((t < 0x1.8000000000000p+1f))
                    {
                        pp_call_v(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(((f32)(pp_f2i_s32((((t * 0x1.fe00000000000p+7f) / 0x1.8000000000000p+1f)))))));
                    }
                (y = (s32)(((s32)(((s16)(pp_ld_s32((((0x80115EA8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(i) * 8u) + 4 /*.y*/))))))));
                (px = (s32)((pp_ld_s32((((0x80115EA8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(i) * 8u) + 0 /*.x*/)) - x)));
                for ((j = (s32)(0)); (j < 9); (j++))
                    {
                        pp_st_u8(((_fp + 12) + (u32)(0) * 1u), pp_ld_u8(((_fp + 0) + (u32)(j) * 1u)));
                        if (((((s32)(pp_ld_u8(((_fp + 0) + (u32)(j) * 1u)))) != 58) && (((s32)(pp_ld_u8(((_fp + 0) + (u32)(j) * 1u)))) != 46)))
                            {
                                pp_st_u8(((_fp + 12) + (u32)(0) * 1u), ((u8)(56)));
                                pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(0)));
                                pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(((s16)(px)))), pp_ai((u32)(((s16)(y)))), pp_ai((u32)((_fp + 12))));
                                pp_st_u8(((_fp + 12) + (u32)(0) * 1u), pp_ld_u8(((_fp + 0) + (u32)(j) * 1u)));
                            }
                        pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(22)));
                        pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(((s16)(px)))), pp_ai((u32)(((s16)(y)))), pp_ai((u32)((_fp + 12))));
                        if (((((j == 1) || (j == 2)) || (j == 4)) || (j == 5)))
                            {
                                (px = (s32)((s32)px + (s32)(pp_div_s32(((w1 + w2)), 2))));
                            }
                        else
                            {
                                (px = (s32)((s32)px + (s32)(w1)));
                            }
                    }
                /* ROM 0x80108A18..0x80108A20: after the 9 glyphs, func_800ED66C(-1.0f) */
                pp_call_v(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af((-0x1.0000000000000p+0f)));
            }
        pp_st_s32((0x80118E20u + (u32)(1) * 4u), 3);
        pp_st_s32((0x80118E20u + (u32)(0) * 4u), 0);
        pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af((-0x1.0000000000000p+0f)));
        return 1;
    }
}

PPRet pp_thunk_func_801084D4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_801084D4((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_801084D4 = { "func_801084D4", 0x801084D4u, "i", 'i', 32, pp_thunk_func_801084D4, 'g' };

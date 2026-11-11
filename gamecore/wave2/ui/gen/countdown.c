/* gamecore/wave2/ui/overrides/countdown.c — HAND override (wave-2 ui).
 *   ROM addr : 0x800FBF88   size: 2672 bytes
 *   started from: SFRush2049-decomp/cloud/work/r5_d/countdown_draft.c : countdown (attempt, port.py slice),
 *                 the previous gen/ file, with TWO call fixes (found by tools/port/regcheck.py,
 *                 CALLSIG fewer args; docs/073 sec. 13):
 *   why/fix 1: func_800D6160 (IPA: mode in t0, map `800D6160 t0`, signature "i") was called
 *     with no argument. ROM 0x800FC21C `jal 0x800D6160`, delay slot 0x800FC220 `move t0, zero`:
 *     the argument is 0.
 *   why/fix 2: speed_set 0x800C9210 (IPA map f20,f22,s1,s2 = blend, amount, first, second;
 *     signature "ffii") was called with no arguments at both sites. ROM: 0x800FC274
 *     `lui at,0x4040; mtc1 at,f22` (f22 = 3.0; the only write of f22 in the function, and
 *     the block 0x800FC268.. has no entry from outside before the calls), then
 *     0x800FC78C/0x800FC7C8 `mtc1 zero, f20`, s1 = 1 (0x800FC790 addiu s1,zero,1 /
 *     0x800FC7CC move s1,s4 with s4 = 1, the value the candidate stores to 0x8013FECB),
 *     s2 = 0 (delay slots 0x800FC798 / 0x800FC7D4 `move s2, zero`):
 *     speed_set(0.0f, 3.0f, 1, 0).
 * Fixed by hand against the ROM disassembly (tools/port2/ui/mipsdis.py countdown);
 * validated by the oracle (gamecore/wave2/ui/test.sh + test/cases_designed.txt). */
#include "pp_rt.h"

void pp_countdown(void);

/* countdown @ 0x800FBF88: mechanically ported by port.py */
void pp_countdown(void)
{
    {
        s32 i;
        s32 ok;
        s32 cnt;
        s32 v;
        u32 pp;
        (v = (s32)(pp_ld_s32(0x801174B4u)));
        if ((v & 262144))
            {
                pp_st_s32(0x801174BCu, 1);
                pp_call_v(0x800C9BE0u, "", "init_state_begin", 0);
                pp_call_v(0x800FAF6Cu, "", "init_state_continue", 0);
                pp_st_s8(0x80150F14u, pp_ld_s8(0x80150EFCu));
                pp_st_s32(0x801174B8u, 524288);
                goto L3;
            }
        if ((v & 524288))
            {
L3:
                if ((((s32)pp_call_i(0x800FB2C8u, "ii", "setup_state_main", 2, pp_ai((u32)(1)), pp_ai((u32)(0)))) != 0))
                    {
                        pp_st_s8(0x801146F0u, ((s8)(1)));
                        pp_st_s32(0x801174B8u, 2097152);
                        pp_call_v(0x800B6138u, "i", "set_race_state", 1, pp_ai((u32)(0)));
                        goto L7;
                    }
                pp_call_v(0x800C813Cu, "ii", "func_800C813C", 2, pp_ai((u32)(0)), pp_ai((u32)(1)));
                goto done;
            }
        if ((v & 2097152))
            {
L7:
                if ((((s32)(pp_ld_s8(0x80114650u))) != 0))
                    {
                        goto done;
                    }
                pp_call_v(0x800F8D9Cu, "", "camera_race_setup", 0);
                pp_call_v(0x800EC0DCu, "", "race_init_helper", 0);
                pp_call_v(0x800BD2C8u, "", "race_setup_1", 0);
                pp_call_v(0x800BEAA0u, "i", "race_setup_2", 1, pp_ai((u32)(((s32)(pp_ld_s16(((0x8014A250u + (u32)(0) * 2056u) + 1990 /*.idx*/)))))));
                if ((((s32)(pp_ld_s8(0x801146F0u))) != 0))
                    {
                        pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(0x1.c000000000000p+1f));
                        pp_call_v(0x800E762Cu, "i", "func_800E762C", 1, pp_ai((u32)(pp_f2i_s32(((0x1.c000000000000p+1f * pp_ld_f32(0x8002AFB4u)))))));
                        pp_st_s8(0x801146F0u, ((s8)(0)));
                    }
                pp_call_v(0x800FBF2Cu, "", "func_800FBF2C", 0);
                pp_call_v(0x800FBE30u, "", "func_800FBE30", 0);
                pp_call_v(0x800C813Cu, "ii", "func_800C813C", 2, pp_ai((u32)(0)), pp_ai((u32)(1)));
                goto done;
            }
        if ((v & 1048576))
            {
                if ((pp_ld_s32(0x8014A110u) == 1))
                    {
                        pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(0x1.c200000000000p+10f));
                    }
                else
                    if ((pp_ld_s32(0x8014A110u) == 4))
                        {
                            if ((pp_ld_s32(0x801407BCu) == 0))
                                {
                                    pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(((f32)(((pp_ld_s32(0x80140804u) * 60))))));
                                }
                            else
                                {
                                    pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(0x1.2c00000000000p+9f));
                                }
                        }
                    else
                        if ((pp_ld_s32(0x8014A110u) == 5))
                            {
                                pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(0x1.2c00000000000p+8f));
                            }
                        else
                            if ((pp_ld_s32(0x8014A110u) == 6))
                                {
                                    if ((pp_ld_s32(0x80140B08u) == 1))
                                        {
                                            pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(((f32)(((pp_ld_s32(0x80140BD8u) * 60))))));
                                        }
                                    else
                                        {
                                            pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(0x1.2c00000000000p+10f));
                                        }
                                }
                            else
                                {
                                    pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(pp_call_f(0x800FBED8u, "", "func_800FBED8", 0)));
                                }
                pp_call_v(0x800B61A8u, "iiii", "func_800B61A8", 4, pp_ai((u32)(78)), pp_ai((u32)(0)), pp_ai((u32)(1)), pp_ai((u32)(0)));
                pp_call_v(0x800D6160u, "i", "func_800D6160", 1, pp_ai((u32)(0)));   /* ROM: t0 = 0 (delay slot 0x800FC220) */
                pp_call_v(0x800FBE60u, "", "func_800FBE60", 0);
                pp_st_s32(0x801174B8u, 4194304);
                pp_st_f32(0x8014401Cu, pp_ld_f32(0x801543CCu));
                goto done;
            }
        if ((v & 4194304))
            {
                if (((pp_ld_f32(0x8014401Cu) + 0x1.8000000000000p+1f) < pp_ld_f32(0x801543CCu)))
                    {
                        pp_call_v(0x800C813Cu, "ii", "func_800C813C", 2, pp_ai((u32)(0)), pp_ai((u32)(1)));
                        pp_st_f32(0x8014401Cu, pp_ld_f32(0x801543CCu));
                    }
                pp_call_v(0x800FA9B4u, "", "render_viewport_init", 0);
                pp_call_v(0x800FBE30u, "", "func_800FBE30", 0);
                if ((((s32)(pp_ld_s8(0x80142699u))) != 0))
                    {
                        pp_call_v(0x800F7F3Cu, "", "func_800F7F3C", 0);
                        pp_st_s32(0x801174B8u, 16777216);
                        pp_call_v(0x800D510Cu, "", "ghost_race_setup", 0);
                        pp_call_v(0x800D58CCu, "", "records_screen", 0);
                    }
                else
                    if ((((s32)(pp_ld_s8(0x8013FECBu))) != 0))
                        {
                            (ok = (s32)(1));
                            for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                                {
                                    if ((((s32)(pp_ld_s8(0x80142760u))) == 0))
                                        {
                                            if ((((s32)pp_call_i(0x800CF604u, "i", "func_800CF604", 1, pp_ai((u32)(((s32)(((s16)(i)))))))) == 0))
                                                {
                                                    (ok = (s32)(0));
                                                }
                                        }
                                }
                            if (((((s32)pp_call_i(0x800E7DD0u, "", "func_800E7DD0", 0)) != 0) && (ok != 0)))
                                {
                                    if ((pp_ld_s32(0x8014A110u) == 4))
                                        {
                                            pp_call_v(0x800F7F3Cu, "", "func_800F7F3C", 0);
                                        }
                                    pp_st_s32(0x801174B8u, 16777216);
                                    pp_call_v(0x800D510Cu, "", "ghost_race_setup", 0);
                                    pp_call_v(0x800D58CCu, "", "records_screen", 0);
                                }
                            if (((((((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0)) == 0) && (pp_ld_s32(0x8014A110u) != 4)) && (pp_ld_s32(0x8014A110u) != 5)) && (pp_ld_s32(0x8014A110u) != 6)))
                                {
                                    pp_st_s8(0x8013FECBu, ((s8)(0)));
                                    pp_st_s8(0x80142690u, ((s8)(0)));
                                }
                        }
                    else
                        if ((pp_ld_s32(0x8014A110u) == 4))
                            {
                                switch (pp_ld_s32(0x801407BCu))
                                    {
                                        case 0:
                                            if ((((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0)) != 0))
                                                {
                                                    pp_st_s8(0x8013FECBu, ((s8)(1)));
                                                    pp_st_s8(0x80142690u, ((s8)(1)));
                                                }
                                        break;
                                        case 1:
                                            for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                                                {
                                                    if ((pp_ld_s32(((0x80152038u + (u32)(i) * 120u) + 20 /*.key*/)) >= pp_ld_s32(0x80140A00u)))
                                                        {
                                                            pp_st_s8(0x8013FECBu, ((s8)(1)));
                                                            pp_st_s8(0x80142690u, ((s8)(1)));
                                                        }
                                                }
                                        break;
                                        case 2:
                                            (cnt = (s32)(0));
                                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                                            {
                                                if ((((s32)(pp_ld_u16(((u32)((((u32)(pp_ld_u32(((0x80152818u + (u32)(i) * 952u) + 896 /*.pad380*/))) + (u32)(64) * 1u))))))) >= pp_ld_s32(0x80140AD8u)))
                                                    {
                                                        pp_st_u8((((u32)(((u32)((0x80152818u + (u32)(i) * 952u)))) + (u32)(857) * 1u)), ((u8)(1)));
                                                        (cnt++);
                                                    }
                                            }
                                        if ((cnt == ((s32)(pp_ld_s16(0x8014A108u)))))
                                            {
                                                pp_st_s8(0x8013FECBu, ((s8)(1)));
                                                pp_st_s8(0x80142690u, ((s8)(1)));
                                            }
                                        break;
                                    }
                            }
                        else
                            if ((pp_ld_s32(0x8014A110u) == 6))
                                {
                                    if ((pp_ld_s32(0x80140B08u) != 0))
                                        {
                                            if (((pp_ld_s32(0x80140B08u) == 1) && (((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0)) != 0)))
                                                {
                                                    pp_call_v(0x800F7F3Cu, "", "func_800F7F3C", 0);
                                                    pp_st_s8(0x8013FECBu, ((s8)(1)));
                                                    pp_st_s8(0x80142690u, ((s8)(1)));
                                                }
                                        }
                                    else
                                        {
                                            pp_call_v(0x80002790u, "iii", "memset", 3, pp_ai((u32)(0x8015256Cu)), pp_ai((u32)(0)), pp_ai((u32)(4)));
                                            for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                                                {
                                                    ({ u32 _t1 = (0x8015256Cu + (u32)(pp_ld_s8((0x8012E67Cu + (u32)(i) * 1u))) * 1u); pp_st_s8(_t1, (s8)((s32)pp_ld_s8(_t1) + (s32)(((s32)(pp_ld_s8(((0x80152818u + (u32)(i) * 952u) + 931 /*.b3A3*/))))))); });
                                                }
                                            for ((i = (s32)(0)); (i < 4); (i++))
                                                {
                                                    if (((((s32)(pp_ld_s8(0x80114654u))) == 0) && (pp_ld_s32(0x80142510u) == (((s32)(pp_ld_s8((0x8015256Cu + (u32)(i) * 1u)))) + 1))))
                                                        {
                                                            pp_st_s8(0x80114654u, ((s8)(1)));
                                                            pp_call_v(0x800B61A8u, "iiii", "func_800B61A8", 4, pp_ai((u32)(2)), pp_ai((u32)(0)), pp_ai((u32)(2)), pp_ai((u32)(0)));
                                                        }
                                                    if ((((s32)(pp_ld_s8((0x8015256Cu + (u32)(i) * 1u)))) >= pp_ld_s32(0x80142510u)))
                                                        {
                                                            pp_call_v(0x800F7F3Cu, "", "func_800F7F3C", 0);
                                                            pp_st_s8(0x8013FECBu, ((s8)(1)));
                                                            pp_st_s8(0x80142690u, ((s8)(1)));
                                                        }
                                                }
                                        }
                                }
                            else
                                if ((((pp_ld_s32(0x8014A110u) == 0) || (pp_ld_s32(0x8014A110u) == 1)) || (pp_ld_s32(0x8014A110u) == 3)))
                                    {
                                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                                            {
                                                if ((((s32)(pp_ld_s8((((u32)(((u32)((0x80152818u + (u32)(pp_ld_u8(((0x8014A118u + (u32)(i) * 76u) + 0 /*.slot*/))) * 952u)))) + (u32)(239) * 1u))))) == 0))
                                                    {
                                                        goto done;
                                                    }
                                            }
                                        pp_st_s32(0x80143F10u, 0);
                                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                                            {
                                                if ((((s32)(pp_ld_s16(0x80152734u))) == ((s32)(pp_ld_s8(((0x8014A250u + (u32)(i) * 2056u) + 2024 /*.team*/))))))
                                                    {
                                                        pp_st_s32(0x80143F10u, 1);
                                                    }
                                            }
                                        if ((((s32)(pp_ld_s8(0x8013FECBu))) == 0))
                                            {
                                                if ((((s32)(pp_ld_s8(0x80142760u))) != 0))
                                                    {
                                                        pp_st_f32(0x801525F4u, 0x0.0p+0f);
                                                    }
                                                pp_st_s8(0x8013FECBu, ((s8)(1)));
                                                pp_call_v(0x800F7F3Cu, "", "func_800F7F3C", 0);
                                                pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af(0.0f), pp_af(3.0f), pp_ai((u32)(1)), pp_ai((u32)(0)));   /* ROM: f20 = 0, f22 = 3.0, s1 = 1, s2 = 0 */
                                            }
                                    }
                                else
                                    if ((((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0)) != 0))
                                        {
                                            if ((((s32)(pp_ld_s8(0x8013FECBu))) == 0))
                                                {
                                                    pp_st_s8(0x8013FECBu, ((s8)(1)));
                                                    pp_call_v(0x800F7F3Cu, "", "func_800F7F3C", 0);
                                                    pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af(0.0f), pp_af(3.0f), pp_ai((u32)(1)), pp_ai((u32)(0)));   /* ROM: f20 = 0, f22 = 3.0, s1 = 1, s2 = 0 */
                                                }
                                            for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                                                {
                                                    if ((((s32)(pp_ld_s16(0x80152734u))) != ((s32)(pp_ld_s8(((0x8014A250u + (u32)(pp_ld_u8(((0x8014A118u + (u32)(i) * 76u) + 0 /*.slot*/))) * 2056u) + 2024 /*.team*/))))))
                                                        {
                                                            if ((((pp_ld_s32(0x8014A110u) != 2) || (((pp = (u32)(pp_ld_u32((0x80152698u + (u32)(pp_ld_u8(((0x8014A118u + (u32)(i) * 76u) + 0 /*.slot*/))) * 4u))))) == ((u32)(0)))) || ((((s32)(pp_ld_s8(((u32)(((pp_ld_s32(((u32)(((pp_ld_s32(((u32)(pp))) + 40))))) + 0))))))) + 5) < 0)))
                                                                {
                                                                    pp_call_v(0x800B61A8u, "iiii", "func_800B61A8", 4, pp_ai((u32)(22)), pp_ai((u32)(0)), pp_ai((u32)(1)), pp_ai((u32)(0)));
                                                                }
                                                            pp_st_s8(0x80142690u, ((s8)(1)));
                                                            break;
                                                        }
                                                }
                                        }
                goto done;
            }
        if ((v & 16777216))
            {
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_s8(0x80152744u)))); (i++))
                    {
                        pp_call_v(0x800D5828u, "i", "func_800D5828", 1, pp_ai((u32)(((s32)(pp_ld_s16(((0x8014A250u + (u32)(i) * 2056u) + 1990 /*.idx*/)))))));
                        ({ u32 _t2 = ((0x80152818u + (u32)(i) * 952u) + 232 /*.flags*/); pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) & (s32)((~8)))); });
                        pp_call_v(0x800B0180u, "i", "cpak_read", 1, pp_ai((u32)(((s32)(pp_ld_s8(((0x80152818u + (u32)(i) * 952u) + 859 /*.cpak*/)))))));
                    }
                pp_call_v(0x800D5798u, "", "players_frame_update", 0);
                pp_call_v(0x800D5374u, "", "func_800D5374", 0);
                pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(0x1.0000000000000p+2f));
                pp_st_s32(0x801174B8u, 33554432);
                goto done;
            }
        if ((v & 33554432))
            {
                pp_call_v(0x800F64D4u, "", "finish_state_normal", 0);
                goto done;
            }
        if ((v & 8388608))
            {
                pp_call_v(0x800F8B70u, "", "finish_state_alt", 0);
            }
done:
        if ((pp_ld_s32(0x801174B4u) & 6291456))
            {
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x80151AD0u)))); (i++))
                    {
                        pp_call_v(0x800AB18Cu, "ii", "func_800AB18C", 2, pp_ai((u32)(i)), pp_ai((u32)((0x80150B94u + (u32)((i * 38)) * 4u))));
                    }
            }
    }
}

PPRet pp_thunk_countdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_countdown();
    return r;
}
const PPPortInfo pp_info_countdown = { "countdown", 0x800FBF88u, "", 'v', 32, pp_thunk_countdown, 'o' };

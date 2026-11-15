/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : func_8010AEAC
 *   ROM addr : 0x8010AEAC   size: 1652 bytes   image: game
 *   source   : tools/port2/ui/wrap/func_8010AEAC.c : func_8010AEAC (attempt, slice)
 *   oracle   : PASS 8/8 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

s32 pp_func_8010AEAC(u32 state);

/* func_8010AEAC @ 0x8010AEAC: mechanically ported by port.py */
s32 pp_func_8010AEAC(u32 state)
{
    PP_FRAME(_fp, 128);
    {
        s32 index;
        s32 y;
        s16 visible;
        u32 label;
        (void)(state);
        if ((pp_ld_s32(0x80116D0Cu) == 1))
            {
                pp_call_v(0x8010A8D0u, "", "func_8010A8D0", 0);
                return 1;
            }
        pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0x0.0p+0f));
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        ((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(13))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(1)));
        if ((((pp_ld_u32(0x801174B4u) & ((u32)(8126464)))) && ((s32)(pp_ld_s8(0x80116DA8u)))))
            {
                pp_call_v(0x800B4360u, "iiii", "fcvt_wrapper", 4, pp_ai((u32)((_fp + 0))), pp_ai((u32)(0x80121018u)), pp_ai((u32)((pp_ld_s32(0x8015698Cu) + 1))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(233) * 4u)))));
                pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(((s16)((((u32)(160)) - ((pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((s16)((-1)))))) >> 1))))))), pp_ai((u32)(((s16)(10)))), pp_ai((u32)(((u32)((_fp + 0))))));
            }
        else
            {
                (label = (u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(50) * 4u))));
                pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(((s16)((((u32)(160)) - ((pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai((u32)(label)), pp_ai((u32)(((s16)((-1)))))) >> 1))))))), pp_ai((u32)(((s16)(10)))), pp_ai((u32)(label)));
            }
        (y = (s32)(((((s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0)) * 2) + 10)));
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        ((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(11))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        (visible = (s16)(((s16)(0))));
        for ((index = (s32)(0)); (index < 14); (index++))
            {
                if ((((!pp_ld_s32((0x80116D14u + (u32)(index) * 4u))) || (index < ((s32)(pp_ld_s16(0x80149DA2u))))) || (((s32)(visible)) >= ((s32)(pp_ld_s16(0x80149B84u))))))
                    {
                        continue;
                    }
                switch (index)
                    {
                        case 1:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(1)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(13) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(10) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 2:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(2)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(15) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(0) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 3:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(3)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(16) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(1) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 4:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(4)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(17) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(2) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 5:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(5)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(18) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(3) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 6:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(6)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(19) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(4) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 7:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(7)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(20) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(5) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 8:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(8)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(21) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(6) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 9:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(9)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(22) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(7) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 10:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(10)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(23) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(8) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 11:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(11)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(24) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(9) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 12:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(12)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(26) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(18) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 13:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(13)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(14) * 4u)))), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 16 /*MenuAssets.values*/)) + (u32)((((s32)(pp_ld_s8((0x80146108u + (u32)(11) * 1u)))) + ((s32)(pp_ld_u16((pp_ld_u32((0x8017A4E0u + 12 /*MenuAssets.header*/)) + 32 /*ResourceHeader.string_offset*/)))))) * 4u)))));
                        break;
                        case 0:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai((u32)(0)), pp_ai((u32)(160)), pp_ai((u32)(y)), pp_ai((u32)(pp_ld_u32((pp_ld_u32((0x8017A4E0u + 4 /*MenuAssets.labels*/)) + (u32)(25) * 4u)))), pp_ai((u32)(pp_ld_u32((0x801164D0u + (u32)(pp_ld_s16(0x8013FEC8u)) * 4u)))));
                        break;
                    }
                (y = (s32)((s32)y + (s32)(((s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0)))));
                (visible++);
            }
        pp_call_v(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af((-0x1.0000000000000p+0f)));
        pp_call_v(0x800BEA3Cu, "ii", "func_800BEA3C", 2, pp_ai((u32)(pp_ld_u32((0x801146BCu + 0 /*Color4.rgba*/)))), pp_ai((u32)(pp_ld_u32((0x801146C0u + 0 /*Color4.rgba*/)))));
        pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af((-0x1.0000000000000p+0f)));
        return 1;
    }
}

PPRet pp_thunk_func_8010AEAC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8010AEAC((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010AEAC = { "func_8010AEAC", 0x8010AEACu, "i", 'i', 32, pp_thunk_func_8010AEAC, 'g' };

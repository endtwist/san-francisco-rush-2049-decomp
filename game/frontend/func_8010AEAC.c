/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : func_8010AEAC
 *   ROM addr : 0x8010AEAC   size: 1652 bytes   image: game
 *   source   : tools/port2/ui/wrap/func_8010AEAC.c : func_8010AEAC (attempt, slice)
 *   oracle   : PASS 8/8 differentials on game/tests/oracle_ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/frontend/). Do not edit: fix the override. */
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
        (void)state;
        if (pp_ld_s32(0x80116D0Cu) == 1)
            {
                pp_call_v(0x8010A8D0u, "", "func_8010A8D0", 0);
                return 1;
            }
        pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        (s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(13));
        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(1));
        if ((pp_ld_u32(0x801174B4u) & 8126464) && pp_ld_s8(0x80116DA8u))
            {
                pp_call_v(0x800B4360u, "iiii", "fcvt_wrapper", 4, pp_ai(_fp + 0), pp_ai(0x80121018u), pp_ai((u32)(pp_ld_s32(0x8015698Cu) + 1)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 233 * 4u)));
                pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s16)(160 - (pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai(_fp + 0), pp_ai((u32)(s16)-1)) >> 1))), pp_ai(10), pp_ai(_fp + 0));
            }
        else
            {
                label = pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 50 * 4u);
                pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s16)(160 - (pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai(label), pp_ai((u32)(s16)-1)) >> 1))), pp_ai(10), pp_ai(label));
            }
        y = (s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0) * 2 + 10;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        (s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(11));
        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        visible = 0;
        for (index = 0; index < 14; index++)
            {
                if (!pp_ld_s32(0x80116D14u + (u32)index * 4u) || index < pp_ld_s16(0x80149DA2u) || visible >= pp_ld_s16(0x80149B84u))
                    {
                        continue;
                    }
                switch (index)
                    {
                        case 1:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(1), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 13 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 10 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 2:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(2), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 15 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 0 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 3:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(3), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 16 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 1 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 4:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(4), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 17 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 2 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 5:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(5), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 18 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 3 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 6:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(6), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 19 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 4 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 7:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(7), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 20 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 5 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 8:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(8), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 21 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 6 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 9:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(9), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 22 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 7 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 10:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(10), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 23 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 8 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 11:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(11), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 24 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 9 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 12:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(12), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 26 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 18 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 13:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(13), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 14 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 11 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 0:
                            pp_call_v(0x8010A7A4u, "iiiii", "func_8010A7A4", 5, pp_ai(0), pp_ai(160), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 25 * 4u)), pp_ai(pp_ld_u32(0x801164D0u + (u32)pp_ld_s16(0x8013FEC8u) * 4u)));
                        break;
                    }
                y = y + (s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0);
                visible++;
            }
        pp_call_v(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(-1.0f));
        pp_call_v(0x800BEA3Cu, "ii", "func_800BEA3C", 2, pp_ai(pp_ld_u32(0x801146BCu + 0 /*Color4.rgba*/)), pp_ai(pp_ld_u32(0x801146C0u + 0 /*Color4.rgba*/)));
        pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
        return 1;
    }
}

PPRet pp_thunk_func_8010AEAC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_8010AEAC(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010AEAC = { "func_8010AEAC", 0x8010AEACu, "i", 'i', 32, pp_thunk_func_8010AEAC, 'g' };

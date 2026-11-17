/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : check_if_finished_resurrecting
 *   ROM addr : 0x800D1248   size: 324 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D1248.c (byte-matched; lock src/blob/func_800D1248.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/cars/check_if_finished_resurrecting.c (see docs/058). */
#include "pp_rt.h"

void pp_check_if_finished_resurrecting(u32 arg0);

/* check_if_finished_resurrecting @ 0x800D1248: mechanically ported by port.py */
void pp_check_if_finished_resurrecting(u32 arg0)
{
    {
        s16 i;
        s16 idx;
        if (pp_ld_s16(arg0 + 1732 * 1u) != -2)
            {
                return;
            }
        if (pp_ld_s16(0x8014A96Cu))
            {
                if (pp_ld_s16(0x8014A96Cu))
                    {
                        if (pp_ld_s16(0x8014A96Cu))
                            {
                            }
                    }
            }
        pp_st_s16(arg0 + 1820 * 1u, 0);
        pp_st_s16(arg0 + 1732 * 1u, -1);
        pp_st_f32(arg0 + 1748 * 1u, pp_ld_f32(arg0 + 1632 * 1u));
        pp_st_f32(arg0 + 1752 * 1u, pp_ld_f32(arg0 + 1636 * 1u));
        pp_st_f32(arg0 + 1756 * 1u, pp_ld_f32(arg0 + 1640 * 1u));
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(arg0 + 1656 * 1u), pp_ai(arg0 + 1760 * 1u));
        pp_call_v(0x800D11BCu, "i", "syminit", 1, pp_ai(arg0));
        if ((f32)pp_ld_s32(arg0 + 1724 * 1u) >= 44.0f)
            {
                pp_st_s8(arg0 + 1840 * 1u, 2);
                pp_st_s16(arg0 + 1014 * 1u, 2);
                pp_st_s16(arg0 + 1012 * 1u, 2);
            }
        else
            {
                pp_st_s8(arg0 + 1840 * 1u, 1);
                pp_st_s16(arg0 + 1014 * 1u, 1);
                pp_st_s16(arg0 + 1012 * 1u, 1);
            }
        pp_st_f32(arg0 + 72 * 1u, (f32)pp_ld_s32(arg0 + 1724 * 1u));
        i = 0;
        do
            {
                pp_st_f32(arg0 + (u32)(i * 12) * 1u + 156 * 1u, (f32)pp_ld_s32(arg0 + 1724 * 1u));
                pp_st_f32(arg0 + (u32)(i * 92) * 1u + 1144 * 1u, pp_ld_f32(arg0 + (u32)(i * 12) * 1u + 156 * 1u) / pp_ld_f32(arg0 + (u32)(i * 92) * 1u + 1072 * 1u));
                i++;
            }
        while (i < 4);
        idx = pp_ld_s16(arg0 + 1990 * 1u);
        pp_st_s16(0x8014A96Cu + (u32)(idx * 2056) * 1u, 1);
    }
}

PPRet pp_thunk_check_if_finished_resurrecting(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_check_if_finished_resurrecting(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_check_if_finished_resurrecting = { "check_if_finished_resurrecting", 0x800D1248u, "i", 'v', 32, pp_thunk_check_if_finished_resurrecting, 'g' };

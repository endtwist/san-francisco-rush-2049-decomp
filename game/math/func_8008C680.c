/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008C680
 *   ROM addr : 0x8008C680   size: 160 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/sol_high_c680/group.c (byte-matched; lock src/blob/groups/sol_high_c680/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008C680.c (see docs/058). */
#include "pp_rt.h"

static f32 pp_func_8008C5E0(f32 arg0);
f32 pp_func_8008C680(f32 arg0);

static /* func_8008C5E0 @ 0x8008C5E0: mechanically ported by port.py */
f32 pp_func_8008C5E0(f32 arg0)
{
    {
        f32 square;
        f32 constant;
        (square = (f32)((arg0 * arg0)));
        (constant = (f32)(pp_ld_f32(0x801238C0u)));
        return (((((((((((((((((((pp_ld_f32(0x801238C4u) * square)) + pp_ld_f32(0x801238C8u))) * square)) + pp_ld_f32(0x801238CCu))) * square)) + pp_ld_f32(0x801238D0u))) * square)) + constant)) / ((((((((((((((((((square + pp_ld_f32(0x801238D4u))) * square)) + pp_ld_f32(0x801238D8u))) * square)) + pp_ld_f32(0x801238DCu))) * square)) + pp_ld_f32(0x801238E0u))) * square)) + constant)))) * arg0);
    }
}

/* func_8008C680 @ 0x8008C680: mechanically ported by port.py */
f32 pp_func_8008C680(f32 arg0)
{
    {
        if ((arg0 < pp_ld_f32(0x801238E4u)))
            {
                return pp_func_8008C5E0(arg0);
            }
        if ((pp_ld_f32(0x801238E8u) < arg0))
            {
                return (pp_ld_f32(0x801238ECu) - pp_func_8008C5E0((0x1.0000000000000p+0f / arg0)));
            }
        return (pp_func_8008C5E0((((arg0 - 0x1.0000000000000p+0f)) / ((arg0 + 0x1.0000000000000p+0f)))) + pp_ld_f32(0x801238F0u));
    }
}

PPRet pp_thunk_func_8008C680(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_8008C680((f32)a[0].v.f);
    return r;
}
const PPPortInfo pp_info_func_8008C680 = { "func_8008C680", 0x8008C680u, "f", 'f', 32, pp_thunk_func_8008C680, 'g' };

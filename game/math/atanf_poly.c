/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : atanf_poly
 *   ROM addr : 0x8008C5E0   size: 160 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008C5E0.c (byte-matched; lock src/blob/func_8008C5E0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/atanf_poly.c (see docs/058). */
#include "pp_rt.h"

f32 pp_atanf_poly(f32 arg0);

/* atanf_poly @ 0x8008C5E0: mechanically ported by port.py */
f32 pp_atanf_poly(f32 arg0)
{
    {
        f32 new_var2;
        f32 new_var;
        f32 temp_f2;
        f32 new_var3;
        temp_f2 = arg0 * arg0;
        new_var3 = pp_ld_f32(0x801238C0u);
        new_var2 = arg0 * arg0;
        new_var = temp_f2;
        /* if (0) block dropped */
        return (((((pp_ld_f32(0x801238C4u) * new_var2 + pp_ld_f32(0x801238C8u)) * new_var2 + pp_ld_f32(0x801238CCu)) * new_var2 + pp_ld_f32(0x801238D0u)) * new_var + new_var3) / (((((temp_f2 + pp_ld_f32(0x801238D4u)) * new_var2 + pp_ld_f32(0x801238D8u)) * new_var2 + pp_ld_f32(0x801238DCu)) * new_var2 + pp_ld_f32(0x801238E0u)) * new_var2 + new_var3 * 1.0f)) * arg0;
    }
}

PPRet pp_thunk_atanf_poly(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_atanf_poly(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_atanf_poly = { "atanf_poly", 0x8008C5E0u, "f", 'f', 32, pp_thunk_atanf_poly, 'g' };

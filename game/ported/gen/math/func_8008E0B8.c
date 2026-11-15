/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008E0B8
 *   ROM addr : 0x8008E0B8   size: 140 bytes   image: game (0x80086A50)
 *   subsystem: math
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_vector_normalize/group.c (byte-matched; lock src/blob/groups/frontier_vector_normalize/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008E0B8.c (see docs/058). */
#include "pp_rt.h"

static f32 pp_func_8008E098(f32 x, f32 y, f32 z);
f32 pp_func_8008E0B8(u32 v);

static /* func_8008E098 @ 0x8008E098: mechanically ported by port.py */
f32 pp_func_8008E098(f32 x, f32 y, f32 z)
{
    {
        return sqrtf(((((x * x) + (y * y))) + (z * z)));
    }
}

/* func_8008E0B8 @ 0x8008E0B8: mechanically ported by port.py */
f32 pp_func_8008E0B8(u32 v)
{
    {
        f32 length;
        f32 inverse_length;
        (length = (f32)(pp_func_8008E098(pp_ld_f32((v + (u32)(0) * 4u)), pp_ld_f32((v + (u32)(1) * 4u)), pp_ld_f32((v + (u32)(2) * 4u)))));
        if ((length <= pp_ld_f32(0x8012394Cu)))
            {
                return 0x0.0p+0f;
            }
        (inverse_length = (f32)((0x1.0000000000000p+0f / length)));
        ({ u32 _t1 = (v + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(inverse_length))); });
        ({ u32 _t2 = (v + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(inverse_length))); });
        ({ u32 _t3 = (v + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)(inverse_length))); });
        return length;
    }
}

PPRet pp_thunk_func_8008E0B8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_8008E0B8((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008E0B8 = { "func_8008E0B8", 0x8008E0B8u, "i", 'f', 32, pp_thunk_func_8008E0B8, 'g' };

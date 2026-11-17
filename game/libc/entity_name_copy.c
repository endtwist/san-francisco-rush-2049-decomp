/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_name_copy
 *   ROM addr : 0x80092C58   size: 296 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/entity_name_copy.c (byte-matched; lock src/blob/entity_name_copy.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/libc/entity_name_copy.c (see docs/058). */
#include "pp_rt.h"

u32 pp_entity_name_copy(u32 key, u32 base, u32 n, u32 size, u32 compar);

/* entity_name_copy @ 0x80092C58: mechanically ported by port.py */
u32 pp_entity_name_copy(u32 key, u32 base, u32 n, u32 size, u32 compar)
{
    {
        s32 adjust;
        s32 unused;
        u32 end;
        u32 mid;
        s32 result;
        if (n == 0 || size == 0)
            {
                return 0;
            }
        end = base + n * size * 1u;
        while (n != 0)
            {
                mid = base + pp_div_u32(n, 2) * size * 1u;
                result = (s32)pp_call_i(compar, "ii", "indirect", 2, pp_ai(key), pp_ai(mid));
                if (result < 0)
                    {
                        n = pp_div_u32(n, 2);
                    }
                else
                    if (result > 0)
                        {
                            base = mid + size * 1u;
                            adjust = (n & 1) ? 0 : 1;
                            n = pp_div_u32(n, 2) - (u32)adjust;
                        }
                    else
                        {
                            return mid;
                        }
            }
        if (base < end && (s32)pp_call_i(compar, "ii", "indirect", 2, pp_ai(key), pp_ai(base)) == 0)
            {
                return base;
            }
        return 0;
    }
}

PPRet pp_thunk_entity_name_copy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_entity_name_copy(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_entity_name_copy = { "entity_name_copy", 0x80092C58u, "iiiii", 'i', 32, pp_thunk_entity_name_copy, 'g' };

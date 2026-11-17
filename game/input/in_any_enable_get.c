/*
 * in_any_enable_get — reads the per-port "contributes to the ANY pad words" enable.
 *
 * With a port number returns the s8 at 0x80149B64 + port. With -1 returns 1 only if all four ports' flags are set,
 * otherwise 0.
 *
 * ROM: 0x800DDF28 (132 bytes)
 */
#include "pp_rt.h"

s8 pp_in_any_enable_get(s32 arg0);

s8 pp_in_any_enable_get(s32 arg0)
{
    {
        if (arg0 == -1)
            {
                if (pp_ld_s8(0x80149B64u) == 0)
                    {
                        return 0;
                    }
                if (pp_ld_s8(0x80149B65u) == 0)
                    {
                        return 0;
                    }
                if (pp_ld_s8(0x80149B66u) == 0)
                    {
                        return 0;
                    }
                if (pp_ld_s8(0x80149B67u) == 0)
                    {
                        return 0;
                    }
                return 1;
            }
        return pp_ld_s8((u32)arg0 + 2148859904u + (u32)-25756 * 1u);
    }
}

PPRet pp_thunk_in_any_enable_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_in_any_enable_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_in_any_enable_get = { "in_any_enable_get", 0x800DDF28u, "i", 'i', 8, pp_thunk_in_any_enable_get, 'g' };

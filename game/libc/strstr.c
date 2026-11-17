/*
 * strstr — C library strstr.
 *
 * Returns the first position in the string arg0 where the string arg1 occurs, or 0.
 * An empty arg1 matches at arg0; an empty arg0 matches only an empty arg1.
 *
 * ROM: 0x800A464C (128 bytes)
 */
#include "pp_rt.h"

u32 pp_strstr(u32 arg0, u32 arg1);

/* strstr @ 0x800A464C */
u32 pp_strstr(u32 arg0, u32 arg1)
{
    {
        s32 i;
        u32 p;
        if (pp_ld_u8(arg0) == 0)
            {
                if (pp_ld_u8(arg1) != 0)
                    {
                        return 0;
                    }
                return arg0;
            }
        if (pp_ld_u8(arg0) != 0)
            {
                do
                    {
                        i = 0;
                        p = arg1;
                        while (1)
                            {
                                if (pp_ld_u8(p) == 0)
                                    {
                                        return arg0;
                                    }
                                if (pp_ld_u8(p) != pp_ld_u8(arg0 + (u32)i * 1u))
                                    break;
                                i++;
                                p++;
                            }
                    }
                while (pp_ld_u8(++arg0) != 0);
            }
        return 0;
    }
}

PPRet pp_thunk_strstr(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_strstr(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_strstr = { "strstr", 0x800A464Cu, "ii", 'i', 32, pp_thunk_strstr, 'g' };

/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_800B66B0   ROM addr : 0x800B66B0   size: 152 bytes
 *   source   : cloud/work/frontier/agentA/func_800B66B0/group_standin/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in game/frontend/func_800B66B0.c. */
#include "pp_rt.h"

s32 pp_func_800B66B0(u32 str, s16 max);

/* func_800B66B0 @ 0x800B66B0: mechanically ported by port.py */
s32 pp_func_800B66B0(u32 str, s16 max)
{
    {
        s32 count;
        u32 len;
        u8 c;
        count = 0;
        if (pp_ld_u8(str) == 255)
            {
                len = 1;
                do
                    {
                        len = len + 2;
                        count++;
                        if (pp_ld_u8(str + (len - 1) * 1u) == 0 && pp_ld_u8(str + (len - 2) * 1u) == 0)
                            {
                                break;
                            }
                    }
                while (max < 0 || count <= max);
            }
        else
            {
                len = 0;
                do
                    {
                        c = pp_ld_u8(str);
                        len++;
                        count++;
                        str++;
                        if (c == 0)
                            {
                                break;
                            }
                    }
                while (max < 0 || count <= max);
            }
        return (s32)len;
    }
}

PPRet pp_thunk_func_800B66B0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800B66B0(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B66B0 = { "func_800B66B0", 0x800B66B0u, "ii", 'i', 32, pp_thunk_func_800B66B0, 'g' };

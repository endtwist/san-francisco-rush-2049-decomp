/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BD080
 *   ROM addr : 0x800BD080   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/func_800BD080.c (byte-matched; lock src/blob/func_800BD080.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/func_800BD080.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800BD080(u32 dl, u32 value);

/* func_800BD080 @ 0x800BD080: mechanically ported by port.py */
void pp_func_800BD080(u32 dl, u32 value)
{
    {
        u8 op;
        for (; ; dl += 2 * 4u)
            {
                op = (u8)((pp_ld_u32(dl + 0 * 4u) & 4278190080u) >> 24);
                if ((op & 192) == 64 || (op & 192) == 128 || (op >= 9 && op < 64) || (op >= 192 && op < 214))
                    {
                        continue;
                    }
                else
                    if (op == 253)
                        {
                            pp_st_u32(dl + 1 * 4u, value);
                            return;
                        }
                    else
                        if (op == 223)
                            {
                                return;
                            }
                        else
                            {
                                continue;
                            }
            }
    }
}

PPRet pp_thunk_func_800BD080(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800BD080(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BD080 = { "func_800BD080", 0x800BD080u, "ii", 'v', 32, pp_thunk_func_800BD080, 'g' };

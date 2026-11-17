/* GENERATED FILE — build output of game/runtime/shims/gen_shims.py. DO NOT EDIT.
 *   function : memset   (libc memset)
 *   ROM addr : 0x80002790   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_3390.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

u32 pp_memset(u32 dest, s32 c, u32 n);

/* memset @ 0x80002790: mechanically ported by port.py */
u32 pp_memset(u32 dest, s32 c, u32 n)
{
    {
        u32 p = dest;
        s32 alignment;
        u32 words;
        if (c == 0)
            {
                alignment = (s32)(p & 3);
                while (n && alignment > 0 && alignment != 4)
                    {
                        pp_st_u8(p++, 0);
                        alignment++;
                        n--;
                    }
                words = p;
                while (n >= 4)
                    {
                        pp_st_u32(({ u32 _o = words; words += 4u; _o; }), 0);
                        n = n - 4;
                    }
                p = words;
            }
        while (n-- > 0)
            pp_st_u8(p++, (u8)c);
        return dest;
    }
}

PPRet pp_thunk_memset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_memset(a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_memset = { "memset", 0x80002790u, "iii", 'i', 32, pp_thunk_memset, 'g' };

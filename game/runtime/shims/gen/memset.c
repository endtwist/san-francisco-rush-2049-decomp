/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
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
        u32 p = (u32)(((u32)(dest)));
        s32 alignment;
        u32 words;
        if ((c == 0))
            {
                (alignment = (s32)(((s32)((((u32)(p)) & ((u32)(3)))))));
                while (((n && (alignment > 0)) && (alignment != 4)))
                    {
                        pp_st_u8((p++), ((u8)(0)));
                        (alignment++);
                        (n--);
                    }
                (words = (u32)(((u32)(p))));
                while ((n >= ((u32)(4))))
                    {
                        pp_st_u32(({ u32 _o = words; words += 4u; _o; }), ((u32)(0)));
                        (n = (u32)((u32)n - (u32)(((u32)(4)))));
                    }
                (p = (u32)(((u32)(words))));
            }
        while (((n--) > ((u32)(0))))
            pp_st_u8((p++), ((u8)(c)));
        return dest;
    }
}

PPRet pp_thunk_memset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_memset((u32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_memset = { "memset", 0x80002790u, "iii", 'i', 32, pp_thunk_memset, 'g' };

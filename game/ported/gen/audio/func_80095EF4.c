/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80095EF4
 *   ROM addr : 0x80095EF4   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80095EF4.c (byte-matched; lock src/blob/func_80095EF4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80095EF4.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_80095EF4(u32 heap, u32 addr, s32 tag);

/* func_80095EF4 @ 0x80095EF4: mechanically ported by port.py */
u32 pp_func_80095EF4(u32 heap, u32 addr, s32 tag)
{
    {
        u32 p;
        u32 b;
        (p = (u32)((heap + 24 /*Heap.pool*/)));
        while (1)
            {
                if (((p == ((u32)(0))) || (pp_ld_u32((p + 4 /*Pool.base*/)) == ((u32)(0)))))
                    break;
                if (((addr >= ((u32)(pp_ld_u32((p + 4 /*Pool.base*/))))) && (addr < ((u32)((((u32)(pp_ld_u32((p + 4 /*Pool.base*/))) + (u32)(pp_ld_s32((p + 0 /*Pool.count*/))) * 4u)))))))
                    {
                        (addr = (u32)(pp_ld_u32(((u32)(addr)))));
                        break;
                    }
                (p = (u32)(pp_ld_u32((p + 8 /*Pool.next*/))));
            }
        (b = (u32)(pp_ld_u32((heap + 8 /*Heap.blocks*/))));
        while ((b != ((u32)(0))))
            {
                if ((((tag != ((s32)(pp_ld_s8((b + 21 /*Block.tag*/))))) || (addr < ((u32)(b)))) || (((pp_ld_u32((b + 4 /*Block.next*/)) != ((u32)(0))) && (addr >= ((u32)(pp_ld_u32((b + 4 /*Block.next*/)))))))))
                    {
                        (b = (u32)(pp_ld_u32((b + 4 /*Block.next*/))));
                    }
                else
                    break;
            }
        return b;
    }
}

PPRet pp_thunk_func_80095EF4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_80095EF4((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_80095EF4 = { "func_80095EF4", 0x80095EF4u, "iii", 'i', 32, pp_thunk_func_80095EF4, 'g' };

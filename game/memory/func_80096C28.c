/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80096C28
 *   ROM addr : 0x80096C28   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80096C28.c (byte-matched; lock src/blob/func_80096C28.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80096C28.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80096C28(u32 table, u32 header);

/* func_80096C28 @ 0x80096C28: mechanically ported by port.py */
void pp_func_80096C28(u32 table, u32 header)
{
    {
        s32 i;
        u32 e;
        if ((table != ((u32)(0))))
            {
                pp_st_u32((table + 0 /*Table.header*/), header);
                pp_st_u32((table + 8 /*Table.entries*/), ((u32)(pp_ld_u32((header + 0 /*Header.entries*/)))));
                pp_st_s32((table + 4 /*Table.count*/), pp_ld_s32((header + 4 /*Header.count*/)));
                if ((!((pp_ld_u32((header + 0 /*Header.entries*/)) & 2147483648u))))
                    {
                        pp_st_u32((table + 8 /*Table.entries*/), ((u32)(((((u32)(pp_ld_u32((table + 8 /*Table.entries*/)))) + ((u32)(header)))))));
                        pp_st_u32((pp_ld_u32((table + 0 /*Table.header*/)) + 0 /*Header.entries*/), ((u32)(pp_ld_u32((table + 8 /*Table.entries*/)))));
                        for ((i = (s32)(0)); (i < pp_ld_s32((table + 4 /*Table.count*/))); (i++))
                            {
                                (e = (u32)((pp_ld_u32((table + 8 /*Table.entries*/)) + (u32)(i) * 12u)));
                                ({ u32 _t1 = (e + 4 /*Entry.offset*/); pp_st_s32(_t1, (s32)((u32)pp_ld_s32(_t1) + (u32)(((u32)(header))))); });
                            }
                    }
            }
    }
}

PPRet pp_thunk_func_80096C28(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80096C28((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_80096C28 = { "func_80096C28", 0x80096C28u, "ii", 'v', 32, pp_thunk_func_80096C28, 'g' };

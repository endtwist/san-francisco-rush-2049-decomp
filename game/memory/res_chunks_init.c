/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : res_chunks_init
 *   ROM addr : 0x80096C28   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80096C28.c (byte-matched; lock src/blob/func_80096C28.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/res_chunks_init.c (see docs/058). */
#include "pp_rt.h"

void pp_res_chunks_init(u32 table, u32 header);

/* res_chunks_init @ 0x80096C28: mechanically ported by port.py */
void pp_res_chunks_init(u32 table, u32 header)
{
    {
        s32 i;
        u32 e;
        if (table != 0)
            {
                pp_st_u32(table + 0 /*Table.header*/, header);
                pp_st_u32(table + 8 /*Table.entries*/, pp_ld_u32(header + 0 /*Header.entries*/));
                pp_st_s32(table + 4 /*Table.count*/, pp_ld_s32(header + 4 /*Header.count*/));
                if (!(pp_ld_u32(header + 0 /*Header.entries*/) & 2147483648u))
                    {
                        pp_st_u32(table + 8 /*Table.entries*/, pp_ld_u32(table + 8 /*Table.entries*/) + header);
                        pp_st_u32(pp_ld_u32(table + 0 /*Table.header*/) + 0 /*Header.entries*/, pp_ld_u32(table + 8 /*Table.entries*/));
                        for (i = 0; i < pp_ld_s32(table + 4 /*Table.count*/); i++)
                            {
                                e = pp_ld_u32(table + 8 /*Table.entries*/) + (u32)i * 12u;
                                pp_st_s32(e + 4 /*Entry.offset*/, (s32)((u32)pp_ld_s32(e + 4 /*Entry.offset*/) + header));
                            }
                    }
            }
    }
}

PPRet pp_thunk_res_chunks_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_chunks_init(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_res_chunks_init = { "res_chunks_init", 0x80096C28u, "ii", 'v', 32, pp_thunk_res_chunks_init, 'g' };

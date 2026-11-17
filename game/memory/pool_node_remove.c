/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pool_node_remove
 *   ROM addr : 0x800AFA84   size: 164 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/func_800AFA84.c (byte-matched; lock src/blob/func_800AFA84.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/pool_node_remove.c (see docs/058). */
#include "pp_rt.h"

void pp_pool_node_remove(u32 pool, u32 node);

/* pool_node_remove @ 0x800AFA84: mechanically ported by port.py */
void pp_pool_node_remove(u32 pool, u32 node)
{
    {
        u32 cur;
        u32 prev;
        if (node)
            {
                if (pp_ld_u8(pool + 0 /*Pool.doubly*/))
                    {
                        if (pp_ld_u32(node + 0 /*Node.prev*/))
                            pp_st_u32(pp_ld_u32(node + 0 /*Node.prev*/) + 4 /*Node.next*/, pp_ld_u32(node + 4 /*Node.next*/));
                        cur = pp_ld_u32(node + 4 /*Node.next*/);
                        if (cur)
                            pp_st_u32(cur + 0 /*Node.prev*/, pp_ld_u32(node + 0 /*Node.prev*/));
                        else
                            pp_st_u32(pool + 16 /*Pool.active*/, pp_ld_u32(node + 0 /*Node.prev*/));
                    }
                else
                    {
                        cur = pp_ld_u32(pool + 16 /*Pool.active*/);
                        prev = 0;
                        while (cur)
                            {
                                if (node == cur)
                                    {
                                        if (prev)
                                            pp_st_u32(prev + 0 /*Node.prev*/, pp_ld_u32(node + 0 /*Node.prev*/));
                                        else
                                            pp_st_u32(pool + 16 /*Pool.active*/, pp_ld_u32(node + 0 /*Node.prev*/));
                                        break;
                                    }
                                prev = cur;
                                cur = pp_ld_u32(cur + 0 /*Node.prev*/);
                            }
                    }
                pp_st_u32(node + 0 /*Node.prev*/, pp_ld_u32(pool + 20 /*Pool.free*/));
                pp_st_u32(pool + 20 /*Pool.free*/, node);
            }
    }
}

PPRet pp_thunk_pool_node_remove(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pool_node_remove(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pool_node_remove = { "pool_node_remove", 0x800AFA84u, "ii", 'v', 32, pp_thunk_pool_node_remove, 'g' };

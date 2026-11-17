/*
 * poly_pool_reset — empties and re-initialises the poly record pool.
 *
 * Walks the pool at 0x80155220: for each active node it frees the node's data
 * record (poly_record_free) and returns the node to the free list
 * (pool_node_remove). It then re-initialises the pool for 100 nodes of 36 bytes
 * at 0x80155B30 in doubly-linked mode, rebuilds the free list
 * (pool_linked_list_init) and zeroes the 2208 bytes at 0x80155290.
 *
 * ROM: 0x800B0580 (152 bytes)
 */
#include "pp_rt.h"

void pp_poly_pool_reset(void);

/* poly_pool_reset @ 0x800B0580 */
void pp_poly_pool_reset(void)
{
    {
        u32 n;
        while (pp_ld_u32(0x80155220u + 16 /*Pool.head*/) != 0)
            {
                n = pp_ld_u32(0x80155220u + 16 /*Pool.head*/);
                pp_call_v(0x8008D0C0u, "i", "poly_record_free", 1, pp_ai(pp_ld_u32(n + 12 /*Node.data*/)));
                pp_call_v(0x800AFA84u, "ii", "pool_node_remove", 2, pp_ai(0x80155220u), pp_ai(n));
            }
        {
            pp_st_u32(0x80155220u + 12 /*Pool.mem*/, 0x80155B30u);
            pp_st_s32(0x80155220u + 4 /*Pool.count*/, 100);
            pp_st_s32(0x80155220u + 8 /*Pool.size*/, 36);
            pp_st_u8(0x80155220u + 0 /*Pool.flag*/, 1);
        }
        ;
        pp_call_v(0x800B04D0u, "i", "pool_linked_list_init", 1, pp_ai(0x80155220u));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80155290u), pp_ai(0), pp_ai(2208));
    }
}

PPRet pp_thunk_poly_pool_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_poly_pool_reset();
    return r;
}
const PPPortInfo pp_info_poly_pool_reset = { "poly_pool_reset", 0x800B0580u, "", 'v', 32, pp_thunk_poly_pool_reset, 'g' };

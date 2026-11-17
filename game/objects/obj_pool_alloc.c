/*
 * obj_pool_alloc — takes a node from a pool's free list into its used list.
 *
 * arg0 is the pool header: free list head at +20, used list head at +16, and a
 * byte at +0 that says the used list is doubly linked. Returns 0 when the free
 * list is empty. Otherwise the node is pushed on the front of the used list
 * (with its back link, +4, set when the pool is doubly linked) and returned.
 *
 * ROM: 0x8008E3C0 (72 bytes)
 */
#include "pp_rt.h"

u32 pp_obj_pool_alloc(u32 arg0);

/* obj_pool_alloc @ 0x8008E3C0 */
u32 pp_obj_pool_alloc(u32 arg0)
{
    {
        u32 temp_v0;
        u32 temp_v1;
        temp_v1 = pp_ld_u32(arg0 + 20 * 1u);
        if (temp_v1 != 0)
            {
                pp_st_u32(arg0 + 20 * 1u, pp_ld_u32(temp_v1 + 0 * 1u));
                pp_st_u32(temp_v1 + 0 * 1u, pp_ld_u32(arg0 + 16 * 1u));
                if (pp_ld_u8(arg0 + 0 * 1u) != 0)
                    {
                        pp_st_s32(temp_v1 + 4 * 1u, 0);
                        temp_v0 = pp_ld_u32(arg0 + 16 * 1u);
                        if (temp_v0 != 0)
                            {
                                pp_st_u32(temp_v0 + 4 * 1u, temp_v1);
                            }
                    }
                pp_st_u32(arg0 + 16 * 1u, temp_v1);
            }
        return temp_v1;
    }
}

PPRet pp_thunk_obj_pool_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_obj_pool_alloc(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_obj_pool_alloc = { "obj_pool_alloc", 0x8008E3C0u, "i", 'i', 32, pp_thunk_obj_pool_alloc, 'g' };

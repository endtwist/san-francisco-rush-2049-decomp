/*
 * pool_linked_list_init — builds a pool's free list.
 *
 * The pool header holds a doubly-linked flag (+0), the node count (+4), the
 * node size (+8), the node memory (+12), the active list (+16) and the free
 * list (+20). It clears the active list, sets the free list to the start of
 * the node memory, and chains the nodes through their first word so each one
 * points to the next and the last to 0.
 *
 * ROM: 0x800B04D0 (128 bytes)
 */
#include "pp_rt.h"

void pp_pool_linked_list_init(u32 p);

/* pool_linked_list_init @ 0x800B04D0 */
void pp_pool_linked_list_init(u32 p)
{
    {
        u32 m = pp_ld_u32(p + 12 /*.mem*/);
        s32 i;
        pp_st_s32(p + 16 /*.f16*/, 0);
        pp_st_u32(p + 20 /*.free*/, m);
        if (m != 0)
            {
                for (i = 0; i < pp_ld_s32(p + 4 /*.count*/) - 1; i++)
                    {
                        pp_st_u32(m + (u32)(i * pp_ld_s32(p + 8 /*.size*/)) * 1u, m + (u32)((i + 1) * pp_ld_s32(p + 8 /*.size*/)) * 1u);
                    }
                pp_st_u32(m + (u32)(i * pp_ld_s32(p + 8 /*.size*/)) * 1u, 0);
            }
    }
}

PPRet pp_thunk_pool_linked_list_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pool_linked_list_init(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pool_linked_list_init = { "pool_linked_list_init", 0x800B04D0u, "i", 'v', 32, pp_thunk_pool_linked_list_init, 'g' };

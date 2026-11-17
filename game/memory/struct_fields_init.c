/*
 * struct_fields_init — fills in a pool header and builds its free list.
 *
 * Stores arg1 as the node memory (+12), arg3 as the node count (+4), arg2 as
 * the node size (+8) and arg4 as the doubly-linked flag (+0), then calls
 * pool_linked_list_init.
 *
 * ROM: 0x800B0550 (48 bytes)
 */
#include "pp_rt.h"

void pp_struct_fields_init(u32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4);

/* struct_fields_init @ 0x800B0550 */
void pp_struct_fields_init(u32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4)
{
    {
        pp_st_s32(arg0 + 12 * 1u, arg1);
        pp_st_s32(arg0 + 4 * 1u, arg3);
        pp_st_s32(arg0 + 8 * 1u, arg2);
        pp_st_u8(arg0 + 0 * 1u, arg4);
        pp_call_v(0x800B04D0u, "i", "pool_linked_list_init", 1, pp_ai(arg0));
    }
}

PPRet pp_thunk_struct_fields_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_struct_fields_init(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (u8)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_struct_fields_init = { "struct_fields_init", 0x800B0550u, "iiiii", 'v', 32, pp_thunk_struct_fields_init, 'g' };

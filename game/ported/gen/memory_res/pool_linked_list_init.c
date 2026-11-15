/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pool_linked_list_init
 *   ROM addr : 0x800B04D0   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/pool_linked_list_init.c (byte-matched; lock src/blob/pool_linked_list_init.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/pool_linked_list_init.c (see docs/058). */
#include "pp_rt.h"

void pp_pool_linked_list_init(u32 p);

/* pool_linked_list_init @ 0x800B04D0: mechanically ported by port.py */
void pp_pool_linked_list_init(u32 p)
{
    {
        u32 m = (u32)(pp_ld_u32((p + 12 /*.mem*/)));
        s32 i;
        pp_st_s32((p + 16 /*.f16*/), 0);
        pp_st_u32((p + 20 /*.free*/), m);
        if ((m != ((u32)(0))))
            {
                for ((i = (s32)(0)); (i < (pp_ld_s32((p + 4 /*.count*/)) - 1)); (i++))
                    {
                        pp_st_u32(((u32)((((u32)(m) + (u32)((i * pp_ld_s32((p + 8 /*.size*/)))) * 1u)))), ((u32)(m) + (u32)((((i + 1)) * pp_ld_s32((p + 8 /*.size*/)))) * 1u));
                    }
                pp_st_u32(((u32)((((u32)(m) + (u32)((i * pp_ld_s32((p + 8 /*.size*/)))) * 1u)))), ((u32)(0)));
            }
    }
}

PPRet pp_thunk_pool_linked_list_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pool_linked_list_init((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pool_linked_list_init = { "pool_linked_list_init", 0x800B04D0u, "i", 'v', 32, pp_thunk_pool_linked_list_init, 'g' };

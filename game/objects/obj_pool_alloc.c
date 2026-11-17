/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : obj_pool_alloc
 *   ROM addr : 0x8008E3C0   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008E3C0.c (byte-matched; lock src/blob/func_8008E3C0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/obj_pool_alloc.c (see docs/058). */
#include "pp_rt.h"

u32 pp_obj_pool_alloc(u32 arg0);

/* obj_pool_alloc @ 0x8008E3C0: mechanically ported by port.py */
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

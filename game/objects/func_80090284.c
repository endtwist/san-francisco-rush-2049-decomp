/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80090284
 *   ROM addr : 0x80090284   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80090284.c (byte-matched; lock src/blob/func_80090284.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/func_80090284.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_80090284(void);

/* func_80090284 @ 0x80090284: mechanically ported by port.py */
u32 pp_func_80090284(void)
{
    {
        u32 node;
        if (!pp_ld_u32(0x801392C8u))
            return 0;
        node = pp_ld_u32(0x801392C8u);
        pp_st_u32(0x801392C8u, pp_ld_u32(node + 0 /*Node.next*/));
        pp_st_s16(0x8012E66Cu, (s16)(pp_ld_s16(0x8012E66Cu) + 1));
        if (pp_ld_s16(0x8012E66Cu) > pp_ld_s16(0x8012E678u))
            pp_st_s16(0x8012E678u, pp_ld_s16(0x8012E66Cu));
        pp_st_u32(node + 0 /*Node.next*/, 0);
        pp_st_s16(node + 4 /*Node.field4*/, 0);
        pp_st_s16(node + 6 /*Node.field6*/, -1);
        pp_st_s16(node + 8 /*Node.field8*/, 0);
        pp_st_u32(node + 12 /*Node.fieldC*/, 0);
        pp_st_u32(node + 20 /*Node.field14*/, 0);
        pp_st_f32(node + 16 /*Node.field10*/, 0.0f);
        return node;
    }
}

PPRet pp_thunk_func_80090284(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_func_80090284();
    return r;
}
const PPPortInfo pp_info_func_80090284 = { "func_80090284", 0x80090284u, "", 'i', 32, pp_thunk_func_80090284, 'g' };

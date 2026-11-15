/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80090284
 *   ROM addr : 0x80090284   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80090284.c (byte-matched; lock src/blob/func_80090284.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80090284.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_80090284(void);

/* func_80090284 @ 0x80090284: mechanically ported by port.py */
u32 pp_func_80090284(void)
{
    {
        u32 node;
        if ((!pp_ld_u32(0x801392C8u)))
            return ((u32)(0));
        (node = (u32)(pp_ld_u32(0x801392C8u)));
        pp_st_u32(0x801392C8u, pp_ld_u32((node + 0 /*Node.next*/)));
        ({ u32 _t1 = 0x8012E66Cu; s16 _o = pp_ld_s16(_t1); s16 _n = (s16)(_o + 1); pp_st_s16(_t1, _n); _o; });
        if ((((s32)(pp_ld_s16(0x8012E66Cu))) > ((s32)(pp_ld_s16(0x8012E678u)))))
            pp_st_s16(0x8012E678u, pp_ld_s16(0x8012E66Cu));
        pp_st_u32((node + 0 /*Node.next*/), ((u32)(0)));
        pp_st_s16((node + 4 /*Node.field4*/), ((s16)(0)));
        pp_st_s16((node + 6 /*Node.field6*/), ((s16)((-1))));
        pp_st_s16((node + 8 /*Node.field8*/), ((s16)(0)));
        pp_st_u32((node + 12 /*Node.fieldC*/), ((u32)(0)));
        pp_st_u32((node + 20 /*Node.field14*/), ((u32)(0)));
        pp_st_f32((node + 16 /*Node.field10*/), 0x0.0p+0f);
        return node;
    }
}

PPRet pp_thunk_func_80090284(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_80090284();
    return r;
}
const PPPortInfo pp_info_func_80090284 = { "func_80090284", 0x80090284u, "", 'i', 32, pp_thunk_func_80090284, 'g' };

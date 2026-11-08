/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D18D8
 *   ROM addr : 0x800D18D8   size: 164 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800D18D8.c (byte-matched; lock src/blob/func_800D18D8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D18D8.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800D18D8(void);

/* func_800D18D8 @ 0x800D18D8: mechanically ported by port.py */
u32 pp_func_800D18D8(void)
{
    {
        u32 node = (u32)(pp_ld_u32((0x80149808u + 8 /*List16.head*/)));
        pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)(0x80149808u)), pp_ai((u32)(node)));
        pp_st_u8((node + 12 /*Node16.busy*/), ((u8)(0)));
        pp_st_u32((node + 8 /*Node16.value*/), (((pp_ld_u32(0x80110258u) << ((pp_ld_u32(0x801460F8u)) & 31))) | ((pp_ld_u32((node + 8 /*Node16.value*/)) & pp_ld_u32(0x80146104u)))));
        if ((pp_ld_u32(0x80110258u) >= ((((~pp_ld_u32(0x80146104u))) >> ((((pp_ld_u32(0x801460F8u) + ((u32)(1))))) & 31)))))
            pp_st_u32(0x80110258u, ((u32)(1)));
        else
            ({ u32 _t1 = 0x80110258u; u32 _o = pp_ld_u32(_t1); u32 _n = (u32)(_o + 1); pp_st_u32(_t1, _n); _o; });
        return node;
    }
}

PPRet pp_thunk_func_800D18D8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800D18D8();
    return r;
}
const PPPortInfo pp_info_func_800D18D8 = { "func_800D18D8", 0x800D18D8u, "", 'i', 32, pp_thunk_func_800D18D8, 'g' };

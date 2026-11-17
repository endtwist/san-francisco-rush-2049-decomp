/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CC848
 *   ROM addr : 0x800CC848   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800CC848.c (byte-matched; lock src/blob/func_800CC848.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/func_800CC848.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800CC848(u32 object, s32 action);

/* func_800CC848 @ 0x800CC848: mechanically ported by port.py */
s32 pp_func_800CC848(u32 object, s32 action)
{
    {
        u32 node = pp_ld_u32(pp_ld_u32(object) + 8 /*Object.node*/);
        s32 car;
        s32 status = 1;
        if (!node)
            return status;
        car = pp_ld_u8(pp_ld_u32(node + 0 /*Node.owner*/) + 16 /*Owner.car*/);
        status = pp_ld_s8(0x80144030u + (u32)car * 772u + 1 /*Car.enabled*/);
        if (!status)
            return 0;
        if (!action)
            return 1;
        return (s32)pp_call_i(0x800A1A60u, "i", "func_800A1A60", 1, pp_ai(node));
    }
}

PPRet pp_thunk_func_800CC848(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800CC848(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CC848 = { "func_800CC848", 0x800CC848u, "ii", 'i', 32, pp_thunk_func_800CC848, 'g' };

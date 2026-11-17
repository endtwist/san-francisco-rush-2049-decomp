/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : callback_return_true
 *   ROM addr : 0x80100D24   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80100D24.c (byte-matched; lock src/blob/func_80100D24.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/boot/callback_return_true.c (see docs/058). */
#include "pp_rt.h"

s32 pp_callback_return_true(s32 arg0);

/* callback_return_true @ 0x80100D24: mechanically ported by port.py */
s32 pp_callback_return_true(s32 arg0)
{
    {
        return 1;
    }
}

PPRet pp_thunk_callback_return_true(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_callback_return_true((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_callback_return_true = { "callback_return_true", 0x80100D24u, "i", 'i', 32, pp_thunk_callback_return_true, 'g' };

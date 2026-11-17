/*
 * callback_return_true — a callback that does nothing and returns 1.
 *
 * ROM: 0x80100D24 (12 bytes)
 */
#include "pp_rt.h"

s32 pp_callback_return_true(s32 arg0);

/* callback_return_true @ 0x80100D24 */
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

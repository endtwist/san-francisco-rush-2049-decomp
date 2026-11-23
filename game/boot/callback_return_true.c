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

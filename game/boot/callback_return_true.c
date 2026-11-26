/*
 * callback_return_true — a callback that does nothing and returns 1.
 *
 * ROM: 0x80100D24 (12 bytes)
 */
#include "native/types.h"

s32 pp_callback_return_true(Blit *blit)
{
    (void)blit;
    return 1;
}

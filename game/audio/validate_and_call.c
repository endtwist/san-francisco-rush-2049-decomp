/*
 * validate_and_call — strncmp of two strings up to 15 characters, with a
 * null check.
 *
 * Returns -1 if either pointer is 0; otherwise returns the result of the
 * libc strncmp (ROM 0x800950AC) on the two strings with a length of 15.
 *
 * ROM: 0x80095120 (52 bytes)
 */
#include "pp_rt.h"

s32 pp_validate_and_call(u32 arg0, u32 arg1);

s32 pp_validate_and_call(u32 arg0, u32 arg1)
{
    {
        if (arg0 == 0 || arg1 == 0)
            {
                return -1;
            }
        return (s32)pp_call_i(0x800950ACu, "iii", "strncmp", 3, pp_ai(arg0), pp_ai(arg1), pp_ai(15));
    }
}

PPRet pp_thunk_validate_and_call(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_validate_and_call(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_validate_and_call = { "validate_and_call", 0x80095120u, "ii", 'i', 32, pp_thunk_validate_and_call, 'g' };

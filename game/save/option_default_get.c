/*
 * option_default_get — default value of option byte n.
 *
 * Returns the built-in default (0..69) for option selectors 0..40. Option
 * 9 defaults to 1 when the word at 0x80000300 (the console's TV type) is
 * 0. A selector above 40 falls off the end without returning a value.
 *
 * ROM: 0x800CCB40 (396 bytes)
 * Native: the defaults are a table indexed by the selector (0 to 40); option 9 is 1 on a console whose TV type word (unk_80000300) is 0.
 * A selector outside 0 to 40 returned no value in the original (it fell off the end); here it returns -1.
 */
#include "pp_rt.h"
#include "native/types.h"

s8 pp_option_default_get(s32 selector);

s8 pp_option_default_get(s32 selector)
{
    static const s8 defaults[41] = {
        1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
        1, 1, 10, 10, 12, 0, 0, 0, 1, 0,
        0, 3, 5, 1, 2, 0, 2, 0, 0, 0,
        0, 0, 0, 0, 69, 5, 30, 0, 10, 8,
        0,
    };

    if (selector < 0 || selector > 40) {
        return -1;
    }
    if (selector == 9) {
        return (s8)(unk_80000300 == 0);
    }
    return defaults[selector];
}

PPRet pp_thunk_option_default_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_option_default_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_option_default_get = { "option_default_get", 0x800CCB40u, "i", 'i', 8, pp_thunk_option_default_get, 'g' };

/*
 * option_default_get — default value of an option.
 *
 * Returns the built-in default (0..69) for the option selectors 0 to 40. Option 9 defaults to 1 on a console whose TV type
 * (osTvType) is 0. A selector outside 0 to 40 returned no value in the original (it fell off the end); here it returns -1.
 *
 * ROM: 0x800CCB40 (396 bytes)
 */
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
        return (s8)(osTvType == 0);
    }
    return defaults[selector];
}

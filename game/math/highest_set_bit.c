/*
 * highest_set_bit — index of the highest set bit of a word.
 *
 * Scans from bit 31 down and returns the first bit that is set in the argument.
 * It returns 0 both for an argument of 0 and for an argument whose only set bit
 * is bit 0.
 *
 * ROM: 0x800C8738 (60 bytes)
 */
#include "pp_rt.h"

s32 pp_highest_set_bit(s32 arg0);

/* highest_set_bit @ 0x800C8738 */
s32 pp_highest_set_bit(s32 arg0)
{
    {
        u32 temp_t9;
        s32 var_v1;
        var_v1 = 31;
loop_1:
        if ((1 << (var_v1 & 31)) & arg0)
            {
                return var_v1;
            }
        var_v1 = (var_v1 - 1) & 255;
        temp_t9 = (u32)var_v1;
        var_v1 = (s32)temp_t9;
        if (temp_t9 == 0)
            {
                return 0;
            }
        goto loop_1;
    }
}

PPRet pp_thunk_highest_set_bit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_highest_set_bit((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_highest_set_bit = { "highest_set_bit", 0x800C8738u, "i", 'i', 32, pp_thunk_highest_set_bit, 'g' };

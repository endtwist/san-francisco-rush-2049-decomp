/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : highest_set_bit
 *   ROM addr : 0x800C8738   size: 60 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C8738.c (byte-matched; lock src/blob/func_800C8738.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/highest_set_bit.c (see docs/058). */
#include "pp_rt.h"

s32 pp_highest_set_bit(s32 arg0);

/* highest_set_bit @ 0x800C8738: mechanically ported by port.py */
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

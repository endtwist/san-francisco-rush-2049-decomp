/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : heap_poison
 *   ROM addr : 0x80095EC0   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80095EC0.c (byte-matched; lock src/blob/func_80095EC0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/heap_poison.c (see docs/058). */
#include "pp_rt.h"

void pp_heap_poison(u32 arg0, u32 arg1);

/* heap_poison @ 0x80095EC0: mechanically ported by port.py */
void pp_heap_poison(u32 arg0, u32 arg1)
{
    {
        s32 new_var2;
        s32 new_var;
        u32 var_v1;
        u32 var_v0;
        u32 temp_a2;
        ;
        var_v0 = 0;
        new_var = 2147421101;
        var_v1 = arg0;
        if ((arg1 >> 2) != 0)
            {
                do
                    {
                        new_var2 = 4;
                        new_var2 = 1;
                        var_v0 = var_v0 + (u32)new_var2;
                        pp_st_s32(var_v1, new_var);
                        var_v1 += (u32)new_var2 * 4u;
                    }
                while (var_v0 < (arg1 >> 2));
            }
    }
}

PPRet pp_thunk_heap_poison(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_poison(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_poison = { "heap_poison", 0x80095EC0u, "ii", 'v', 32, pp_thunk_heap_poison, 'g' };

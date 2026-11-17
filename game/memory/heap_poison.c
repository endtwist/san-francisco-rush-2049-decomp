/*
 * heap_poison — fills memory with the 0x7FFF0BAD pattern.
 *
 * Writes the word 0x7FFF0BAD to (bytes >> 2) consecutive words from address.
 * heap_free uses it on freed payloads and absorbed block headers.
 *
 * ROM: 0x80095EC0 (52 bytes)
 */
#include "pp_rt.h"

void pp_heap_poison(u32 arg0, u32 arg1);

/* heap_poison @ 0x80095EC0 */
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

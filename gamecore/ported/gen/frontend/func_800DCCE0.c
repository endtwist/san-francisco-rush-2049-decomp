/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DCCE0
 *   ROM addr : 0x800DCCE0   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/codex_control_settings_a4/group.c (byte-matched; lock src/blob/groups/codex_control_settings_a4/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DCCE0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800DCCE0(s32 arg1, s32 arg2);

/* func_800DCCE0 @ 0x800DCCE0: mechanically ported by port.py */
void pp_func_800DCCE0(s32 arg1, s32 arg2)
{
    {
        u32 p;
        s32 v;
        (p = (u32)(((u32)(((u32)((((u32)(0x80153FD8u)))) + (u32)((arg1 * 88)) * 1u)) + (u32)((arg2 * 44)) * 1u)));
        (v = (s32)(pp_ld_s32((((u32)((((u32)(p) + (u32)(32) * 1u))))))));
        if ((((v & 7)) != 0))
            {
                pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)(v)));
                pp_st_u8(p, ((u8)(1)));
            }
    }
}

PPRet pp_thunk_func_800DCCE0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DCCE0((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800DCCE0 = { "func_800DCCE0", 0x800DCCE0u, "ii", 'v', 32, pp_thunk_func_800DCCE0, 'g' };

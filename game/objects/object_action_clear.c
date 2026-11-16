/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : object_action_clear
 *   ROM addr : 0x800D63B8   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/object_action_clear.c (byte-matched; lock src/blob/object_action_clear.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/object_action_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_object_action_clear(void);

/* object_action_clear @ 0x800D63B8: mechanically ported by port.py */
void pp_object_action_clear(void)
{
    PP_FRAME(_fp, 8);
    {
        u32 new_var3;
        u32 new_var2;
        u32 new_var;
        pp_st_u32((_fp + 0), pp_ld_u32((((u32)((((u32)((((u32)((0x80146170u))))) + (u32)(8) * 1u)))))));
        pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)(((u32)(0x80146170u)))), pp_ai((u32)(pp_ld_u32((_fp + 0)))));
        (new_var = (u32)(((u32)(pp_ld_u32(((new_var3 = (u32)((_fp + 0)))))))));
        (new_var2 = (u32)(((u32)((((u32)(new_var) + (u32)(8) * 1u))))));
        pp_st_s8(new_var2, ((s8)(0)));
    }
}

PPRet pp_thunk_object_action_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_object_action_clear();
    return r;
}
const PPPortInfo pp_info_object_action_clear = { "object_action_clear", 0x800D63B8u, "", 'v', 32, pp_thunk_object_action_clear, 'g' };

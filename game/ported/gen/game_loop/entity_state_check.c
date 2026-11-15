/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_state_check
 *   ROM addr : 0x800987E8   size: 120 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/entity_state_check.c (byte-matched; lock src/blob/entity_state_check.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/entity_state_check.c (see docs/058). */
#include "pp_rt.h"

s32 pp_entity_state_check(s32 id);

/* entity_state_check @ 0x800987E8: mechanically ported by port.py */
s32 pp_entity_state_check(s32 id)
{
    {
        u8 slot;
        u32 e;
        if ((id != (-1)))
            {
                (slot = (u8)(((u8)(id))));
                if ((id == pp_ld_s32(((pp_ld_u32(0x80144C48u) + (u32)(slot) * 24u) + 8 /*.id*/))))
                    {
                        if ((((s32)(pp_ld_s8(((pp_ld_u32(0x80144C48u) + (u32)(slot) * 24u) + 1 /*.b1*/)))) != 0))
                            {
                                (e = (u32)(((u32)(pp_ld_u32(0x80144C48u)) + (u32)(((s32)(slot))) * 24u)));
                                return (pp_call_i(0x800201D0u, "i", "func_800201D0", 1, pp_ai((u32)(pp_ld_u32((e + 16 /*.handle*/))))) != ((u32)((-1))));
                            }
                        return 1;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_entity_state_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_entity_state_check((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_entity_state_check = { "entity_state_check", 0x800987E8u, "i", 'i', 32, pp_thunk_entity_state_check, 'g' };

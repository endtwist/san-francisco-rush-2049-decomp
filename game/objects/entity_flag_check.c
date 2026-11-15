/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_flag_check
 *   ROM addr : 0x80098874   size: 100 bytes   image: game (0x80086A50)
 *   subsystem: battle
 *   source   : SFRush2049-decomp/src/blob/groups/entity_flag_check/group.c (byte-matched; lock src/blob/groups/entity_flag_check/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/entity_flag_check.c (see docs/058). */
#include "pp_rt.h"

void pp_entity_flag_check(u32 ipa_s0);

/* entity_flag_check @ 0x80098874: mechanically ported by port.py */
void pp_entity_flag_check(u32 ipa_s0)
{
    {
        pp_st_s32(((u32)((((u32)(((u32)(ipa_s0))) + (u32)((8)) * 1u)))), ((s32)(((pp_ld_s32(((u32)((((u32)(((u32)(ipa_s0))) + (u32)((8)) * 1u))))) & pp_ld_s32(0x80146104u))))));
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(ipa_s0))) + (u32)((13)) * 1u))))))) != 0))
            {
                pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)(((u32)(0x80149860u)))), pp_ai((u32)(ipa_s0)));
                pp_st_s8(((u32)((((u32)(((u32)(ipa_s0))) + (u32)((13)) * 1u)))), ((s8)(0)));
            }
        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(((u32)(0x80149808u)))), pp_ai((u32)(ipa_s0)), pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x80149808u)))) + (u32)((8)) * 1u))))))));
        pp_st_s8(((u32)((((u32)(((u32)(ipa_s0))) + (u32)((12)) * 1u)))), ((s8)(1)));
    }
}

PPRet pp_thunk_entity_flag_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_flag_check((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_entity_flag_check = { "entity_flag_check", 0x80098874u, "i", 'v', 32, pp_thunk_entity_flag_check, 'g' };

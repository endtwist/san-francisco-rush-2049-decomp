/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_flag_check
 *   ROM addr : 0x80098874   size: 100 bytes   image: game (0x80086A50)
 *   subsystem: battle
 *   source   : SFRush2049-decomp/src/blob/groups/entity_flag_check/group.c (byte-matched; lock src/blob/groups/entity_flag_check/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/entity_flag_check.c (see docs/058). */
#include "pp_rt.h"

void pp_entity_flag_check(u32 ipa_s0);

/* entity_flag_check @ 0x80098874: mechanically ported by port.py */
void pp_entity_flag_check(u32 ipa_s0)
{
    {
        pp_st_s32(ipa_s0 + 8 * 1u, pp_ld_s32(ipa_s0 + 8 * 1u) & pp_ld_s32(0x80146104u));
        if (pp_ld_s8(ipa_s0 + 13 * 1u) != 0)
            {
                pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80149860u), pp_ai(ipa_s0));
                pp_st_s8(ipa_s0 + 13 * 1u, 0);
            }
        pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80149808u), pp_ai(ipa_s0), pp_ai(pp_ld_u32(0x80149808u + 8 * 1u)));
        pp_st_s8(ipa_s0 + 12 * 1u, 1);
    }
}

PPRet pp_thunk_entity_flag_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_flag_check(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_entity_flag_check = { "entity_flag_check", 0x80098874u, "i", 'v', 32, pp_thunk_entity_flag_check, 'g' };

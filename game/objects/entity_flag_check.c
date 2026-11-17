/*
 * entity_flag_check — moves a list entry into the active list.
 *
 * Masks the entry's word at +8 with the word at 0x80146104. If the byte at +13
 * is set the entry is first removed from the list at 0x80149860 and the byte
 * cleared. It is then inserted into the list at 0x80149808, before that list's
 * element at +8, and the byte at +12 is set to 1. The entry arrives in the
 * register the caller leaves it in (ipa_s0).
 *
 * ROM: 0x80098874 (100 bytes)
 */
#include "pp_rt.h"

void pp_entity_flag_check(u32 ipa_s0);

/* entity_flag_check @ 0x80098874 */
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

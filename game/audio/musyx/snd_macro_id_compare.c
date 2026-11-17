/*
 * snd_macro_id_compare — bsearch comparator for the macro table: returns the
 * difference of the u16 ids at offset 4 of the two 8-byte entries.
 *
 * ROM: 0x80016BF8 (40 bytes)
 */
#include "pp_rt.h"

s32 pp_snd_macro_id_compare(u32 left, u32 right);

s32 pp_snd_macro_id_compare(u32 left, u32 right)
{
    {
        return pp_ld_u16(left + 4 /*PackedKey.key*/) - pp_ld_u16(right + 4 /*PackedKey.key*/);
    }
}

PPRet pp_thunk_snd_macro_id_compare(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_macro_id_compare(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_macro_id_compare = { "snd_macro_id_compare", 0x80016BF8u, "ii", 'i', 32, pp_thunk_snd_macro_id_compare, 'g' };

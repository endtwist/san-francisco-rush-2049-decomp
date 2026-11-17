/*
 * snd_group_remove_curves — MusyX: drops a reference on each curve id in the
 * 0xFFFF-terminated list `ids` with dataRemoveCurve().
 *
 * ROM: 0x80015120 (88 bytes)
 */
#include "pp_rt.h"

void pp_snd_group_remove_curves(u32 ids);

void pp_snd_group_remove_curves(u32 ids)
{
    {
        u16 id;
        id = pp_ld_u16(ids);
        while (id != 65535)
            {
                (s32)pp_call_i(0x80015F28u, "i", "dataRemoveCurve", 1, pp_ai(id));
                id = pp_ld_u16(({ u32 _o = ids; ids += 2u; ids; }));
            }
    }
}

PPRet pp_thunk_snd_group_remove_curves(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_remove_curves(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_group_remove_curves = { "snd_group_remove_curves", 0x80015120u, "i", 'v', 32, pp_thunk_snd_group_remove_curves, 'g' };

/*
 * snd_group_remove_keymaps — MusyX: drops a reference on each keymap id in
 * the 0xFFFF-terminated list `ids` with dataRemoveKeymap().
 *
 * ROM: 0x80015178 (88 bytes)
 */
#include "pp_rt.h"

void pp_snd_group_remove_keymaps(u32 ids);

void pp_snd_group_remove_keymaps(u32 ids)
{
    {
        u16 id;
        id = pp_ld_u16(ids);
        while (id != 65535)
            {
                (s32)pp_call_i(0x800158D8u, "i", "dataRemoveKeymap", 1, pp_ai(id));
                id = pp_ld_u16(({ u32 _o = ids; ids += 2u; ids; }));
            }
    }
}

PPRet pp_thunk_snd_group_remove_keymaps(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_remove_keymaps(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_group_remove_keymaps = { "snd_group_remove_keymaps", 0x80015178u, "i", 'v', 32, pp_thunk_snd_group_remove_keymaps, 'g' };

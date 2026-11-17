/*
 * snd_group_remove_layers — MusyX: drops a reference on each layer id in the
 * 0xFFFF-terminated list `ids` with dataRemoveLayer().
 *
 * ROM: 0x800151D0 (88 bytes)
 */
#include "pp_rt.h"

void pp_snd_group_remove_layers(u32 ids);

void pp_snd_group_remove_layers(u32 ids)
{
    {
        u16 id;
        id = pp_ld_u16(ids);
        while (id != 65535)
            {
                (s32)pp_call_i(0x80015C0Cu, "i", "dataRemoveLayer", 1, pp_ai(id));
                id = pp_ld_u16(({ u32 _o = ids; ids += 2u; ids; }));
            }
    }
}

PPRet pp_thunk_snd_group_remove_layers(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_remove_layers(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_group_remove_layers = { "snd_group_remove_layers", 0x800151D0u, "i", 'v', 32, pp_thunk_snd_group_remove_layers, 'g' };
